package com.jide.tvcontrol

import android.content.Context
import android.hardware.ConsumerIrManager
import android.net.wifi.WifiManager
import android.util.Base64
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.*
import javax.net.ssl.SSLContext
import javax.net.ssl.X509TrustManager
import java.security.cert.X509Certificate
import okio.ByteString
import org.json.JSONObject
import java.math.BigInteger
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Socket
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.security.KeyPairGenerator
import java.security.KeyStore
import java.security.Signature
import java.security.spec.RSAKeyGenParameterSpec
import java.util.UUID
import java.util.concurrent.TimeUnit
import javax.crypto.Cipher
import javax.security.auth.x500.X500Principal
import android.security.KeyPairGeneratorSpec
import java.util.Calendar

enum class TvBrand { ANDROID_TV, LG_WEBOS, SAMSUNG_TIZEN, IR_ONLY }

enum class RemoteKey(val adb: Int, val samsung: String, val lg: String) {
    POWER(26, "KEY_POWER", "POWER"),
    VOLUME_UP(24, "KEY_VOLUP", "VOLUMEUP"),
    VOLUME_DOWN(25, "KEY_VOLDOWN", "VOLUMEDOWN"),
    MUTE(164, "KEY_MUTE", "MUTE"),
    CHANNEL_UP(166, "KEY_CHUP", "CHANNELUP"),
    CHANNEL_DOWN(167, "KEY_CHDOWN", "CHANNELDOWN"),
    UP(19, "KEY_UP", "UP"),
    DOWN(20, "KEY_DOWN", "DOWN"),
    LEFT(21, "KEY_LEFT", "LEFT"),
    RIGHT(22, "KEY_RIGHT", "RIGHT"),
    OK(23, "KEY_ENTER", "ENTER"),
    BACK(4, "KEY_RETURN", "BACK"),
    HOME(3, "KEY_HOME", "HOME"),
    MENU(82, "KEY_MENU", "MENU"),
    PLAY(126, "KEY_PLAY", "PLAY"),
    PAUSE(127, "KEY_PAUSE", "PAUSE"),
    STOP(86, "KEY_STOP", "STOP"),
    REWIND(89, "KEY_REWIND", "REWIND"),
    FAST_FORWARD(90, "KEY_FF", "FASTFORWARD"),
    INPUT(178, "KEY_SOURCE", "INPUT"),
    DIGIT_0(7, "KEY_0", "0"),
    DIGIT_1(8, "KEY_1", "1"),
    DIGIT_2(9, "KEY_2", "2"),
    DIGIT_3(10, "KEY_3", "3"),
    DIGIT_4(11, "KEY_4", "4"),
    DIGIT_5(12, "KEY_5", "5"),
    DIGIT_6(13, "KEY_6", "6"),
    DIGIT_7(14, "KEY_7", "7"),
    DIGIT_8(15, "KEY_8", "8"),
    DIGIT_9(16, "KEY_9", "9"),
    RED(183, "KEY_RED", "RED"),
    GREEN(184, "KEY_GREEN", "GREEN"),
    YELLOW(185, "KEY_YELLOW", "YELLOW"),
    BLUE(186, "KEY_BLUE", "BLUE")
}

data class TvDevice(
    val name: String,
    val host: String,
    val port: Int,
    val brand: TvBrand
)

class TvProtocolController(private val context: Context) {
    private val trustAll = object : X509TrustManager {
        override fun getAcceptedIssuers(): Array<X509Certificate> = emptyArray()
        override fun checkClientTrusted(chain: Array<out X509Certificate>?, authType: String?) {}
        override fun checkServerTrusted(chain: Array<out X509Certificate>?, authType: String?) {}
    }
    private val sslContext = SSLContext.getInstance("TLS").apply { init(null, arrayOf(trustAll), java.security.SecureRandom()) }
    private val client = OkHttpClient.Builder()
        .sslSocketFactory(sslContext.socketFactory, trustAll)
        .connectTimeout(5, TimeUnit.SECONDS)
        .readTimeout(0, TimeUnit.MILLISECONDS)
        .pingInterval(20, TimeUnit.SECONDS)
        .hostnameVerifier { _, _ -> true }
        .build()
    private var webSocket: WebSocket? = null
    private var activeBrand: TvBrand? = null
    private var activeHost: String? = null
    private var activePort: Int = 5555
    private var samsungToken: String = ""
    private var lgClientKey: String = ""
    private var listener: ((Boolean, String) -> Unit)? = null

    fun setConnectionListener(block: (Boolean, String) -> Unit) { listener = block }

    suspend fun connect(device: TvDevice, savedToken: String = "") = withContext(Dispatchers.IO) {
        disconnect()
        activeBrand = device.brand
        activeHost = device.host
        activePort = device.port
        when (device.brand) {
            TvBrand.LG_WEBOS -> connectLg(device, savedToken)
            TvBrand.SAMSUNG_TIZEN -> {
                samsungToken = savedToken
                connectSamsung(device)
            }
            TvBrand.ANDROID_TV -> {
                AdbWifi(context).connect(device.host, device.port)
                listener?.invoke(true, "Android TV connected")
            }
            TvBrand.IR_ONLY -> listener?.invoke(true, "IR ready")
        }
    }

    suspend fun send(key: RemoteKey) = withContext(Dispatchers.IO) {
        if (activeBrand == TvBrand.IR_ONLY || activeBrand == null) {
            sendIr(key)
        } else {
            val networkFailure = runCatching {
                when (activeBrand) {
                    TvBrand.LG_WEBOS -> sendLg(key)
                    TvBrand.SAMSUNG_TIZEN -> sendSamsung(key)
                    TvBrand.ANDROID_TV -> AdbWifi(context).sendKey(activeHost ?: error("No TV connected"), activePort, key.adb)
                    else -> sendIr(key)
                }
            }.exceptionOrNull()
            if (networkFailure != null) {
                runCatching { sendIr(key) }.getOrElse {
                    throw IllegalStateException("Network: ${networkFailure.message}; IR fallback: ${it.message}")
                }
            }
        }
    }

    suspend fun powerOn(host: String, mac: String) = withContext(Dispatchers.IO) {
        if (mac.isNotBlank()) wakeOnLan(mac) else sendIr(RemoteKey.POWER)
    }

    fun disconnect() {
        webSocket?.close(1000, "disconnect")
        webSocket = null
        activeBrand = null
        activeHost = null
        listener?.invoke(false, "Disconnected")
    }

    private fun connectLg(device: TvDevice, savedToken: String) {
        lgClientKey = savedToken
        val request = Request.Builder().url("wss://${device.host}:3001").build()
        webSocket = client.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(ws: WebSocket, response: Response) {
                val payload = JSONObject().put("type", "register").put("id", "jide-register")
                    .put("payload", JSONObject()
                        .put("pairingType", "PROMPT")
                        .put("client-key", lgClientKey)
                        .put("manifest", JSONObject()
                            .put("manifestVersion", 1)
                            .put("appVersion", "2.0")
                            .put("signed", JSONObject().put("appId", "com.jide.tvcontrol").put("vendorId", "jide"))
                            .put("permissions", org.json.JSONArray(listOf(
                                "CONTROL_AUDIO", "CONTROL_POWER", "READ_RUNNING_APPS",
                                "CONTROL_INPUT_MEDIA_PLAYBACK", "CONTROL_INPUT_TV",
                                "CONTROL_MOUSE_AND_KEYBOARD", "READ_NETWORK_STATE"
                            )))))
                ws.send(payload.toString())
                listener?.invoke(true, "LG webOS pairing request sent")
            }
            override fun onMessage(ws: WebSocket, text: String) {
                val json = runCatching { JSONObject(text) }.getOrNull() ?: return
                val key = json.optJSONObject("payload")?.optString("client-key").orEmpty()
                if (key.isNotBlank()) {
                    lgClientKey = key
                    listener?.invoke(true, "LG webOS paired")
                }
            }
            override fun onFailure(ws: WebSocket, t: Throwable, response: Response?) {
                listener?.invoke(false, "LG connection: ${t.message}")
            }
            override fun onClosed(ws: WebSocket, code: Int, reason: String) {
                listener?.invoke(false, "LG disconnected")
            }
        })
    }

    private fun sendLg(key: RemoteKey) {
        val ws = webSocket ?: error("LG TV is not connected")
        val id = UUID.randomUUID().toString()
        val payload = JSONObject().put("type", "request").put("id", id)
            .put("uri", "ssap://com.webos.service.networkinput/sendSpecialKey")
            .put("payload", JSONObject().put("key", key.lg))
        check(ws.send(payload.toString())) { "LG command could not be queued" }
    }

    private fun connectSamsung(device: TvDevice) {
        val name = Base64.encodeToString("Jide TV Remote".toByteArray(), Base64.NO_WRAP)
        val token = if (samsungToken.isBlank()) "" else "&token=$samsungToken"
        val request = Request.Builder()
            .url("wss://${device.host}:8002/api/v2/channels/samsung.remote.control?name=$name$token")
            .build()
        webSocket = client.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(ws: WebSocket, response: Response) {
                listener?.invoke(true, "Samsung pairing request sent")
            }
            override fun onMessage(ws: WebSocket, text: String) {
                val json = runCatching { JSONObject(text) }.getOrNull() ?: return
                val data = json.optJSONObject("data")
                val token = data?.optString("token").orEmpty()
                if (token.isNotBlank()) {
                    samsungToken = token
                    listener?.invoke(true, "Samsung TV paired")
                }
            }
            override fun onFailure(ws: WebSocket, t: Throwable, response: Response?) {
                listener?.invoke(false, "Samsung connection: ${t.message}")
            }
            override fun onClosed(ws: WebSocket, code: Int, reason: String) {
                listener?.invoke(false, "Samsung disconnected")
            }
        })
    }

    private fun sendSamsung(key: RemoteKey) {
        val ws = webSocket ?: error("Samsung TV is not connected")
        val message = JSONObject().put("method", "ms.remote.control")
            .put("params", JSONObject().put("Cmd", "Click")
                .put("DataOfCmd", key.samsung).put("Option", "false")
                .put("TypeOfRemote", "SendRemoteKey"))
        check(ws.send(message.toString())) { "Samsung command could not be queued" }
    }

    private fun sendIr(key: RemoteKey) {
        val prefs = context.getSharedPreferences("tv_settings", Context.MODE_PRIVATE)
        val patternText = prefs.getString("ir_${key.name}", "").orEmpty()
        require(patternText.isNotBlank()) { "No learned IR pattern for ${key.name}" }
        val ir = context.getSystemService(Context.CONSUMER_IR_SERVICE) as? ConsumerIrManager
            ?: error("No IR blaster on this device")
        check(ir.hasIrEmitter()) { "No IR emitter on this device" }
        val carrier = prefs.getInt("ir_carrier", 38000)
        val pattern = patternText.split(Regex("[,\\s]+")).map { it.toInt() }.toIntArray()
        require(pattern.isNotEmpty() && pattern.size % 2 == 0 && pattern.all { it in 1..100000 })
        ir.transmit(carrier, pattern)
    }

    private fun wakeOnLan(macText: String) {
        val clean = macText.replace(Regex("[^0-9A-Fa-f]"), "")
        require(clean.length == 12) { "Invalid MAC address" }
        val mac = clean.chunked(2).map { it.toInt(16).toByte() }
        val packet = ByteArray(102)
        repeat(6) { packet[it] = 0xff.toByte() }
        repeat(16) { i -> mac.forEachIndexed { j, b -> packet[6 + i * 6 + j] = b } }
        val wifi = context.applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
        val lock = wifi.createMulticastLock("jide-wol").apply { setReferenceCounted(false); acquire() }
        try {
            DatagramSocket().use { socket ->
                socket.broadcast = true
                socket.send(DatagramPacket(packet, packet.size, InetAddress.getByName("255.255.255.255"), 9))
            }
        } finally { if (lock.isHeld) lock.release() }
    }

    fun savedPairingToken(): String = if (activeBrand == TvBrand.LG_WEBOS) lgClientKey else samsungToken
}

private class AdbWifi(private val context: Context) {
    private val localId = 1
    fun connect(host: String, port: Int) {
        Socket().use { socket ->
            socket.connect(InetSocketAddress(host, port), 4000)
            socket.soTimeout = 4000
            val input = socket.getInputStream()
            val output = socket.getOutputStream()
            writePacket(output, CNXN, 0x01000000, 4096, "host::features=shell_v2,cmd\u0000".toByteArray())
            repeat(8) {
                val p = readPacket(input)
                when (p.command) {
                    AUTH -> {
                        if (p.arg0 == AUTH_TOKEN) {
                            val pair = AdbKeyStore.keyPair(context)
                            val signature = Signature.getInstance("SHA1withRSA").run {
                                initSign(pair.private); update(p.data); sign()
                            }
                            writePacket(output, AUTH, AUTH_SIGNATURE, 0, signature)
                            val authReply = readPacket(input)
                            if (authReply.command == AUTH) {
                                writePacket(output, AUTH, AUTH_PUBLIC_KEY, 0, AdbKeyStore.publicKey(pair.public.encoded))
                                throw IllegalStateException("Accept the ADB authorization prompt on the TV, then reconnect")
                            }
                            check(authReply.command == CNXN) { "ADB authentication failed" }
                        }
                    }
                    CNXN -> return
                }
            }
            error("ADB handshake timed out")
        }
    }

    fun sendKey(host: String, port: Int, keyCode: Int) {
        Socket().use { socket ->
            socket.connect(InetSocketAddress(host, port), 4000)
            socket.soTimeout = 4000
            val input = socket.getInputStream()
            val output = socket.getOutputStream()
            writePacket(output, CNXN, 0x01000000, 4096, "host::features=shell_v2,cmd\u0000".toByteArray())
            var authenticated = false
            repeat(10) {
                val p = readPacket(input)
                if (p.command == AUTH && p.arg0 == AUTH_TOKEN) {
                    val pair = AdbKeyStore.keyPair(context)
                    val signature = Signature.getInstance("SHA1withRSA").run {
                        initSign(pair.private); update(p.data); sign()
                    }
                    writePacket(output, AUTH, AUTH_SIGNATURE, 0, signature)
                } else if (p.command == CNXN) {
                    authenticated = true
                    return@repeat
                } else if (p.command == AUTH) {
                    val pair = AdbKeyStore.keyPair(context)
                    writePacket(output, AUTH, AUTH_PUBLIC_KEY, 0, AdbKeyStore.publicKey(pair.public.encoded))
                }
            }
            check(authenticated) { "ADB authorization required. Enable wireless debugging and accept the TV prompt." }
            val command = "shell:input keyevent $keyCode\u0000".toByteArray()
            writePacket(output, OPEN, localId, 0, command)
            val ok = readPacket(input)
            check(ok.command == OKAY || ok.command == WRTE) { "ADB shell channel failed" }
            if (ok.command == OKAY) {
                val response = runCatching { readPacket(input) }.getOrNull()
                if (response?.command == WRTE) writePacket(output, OKAY, localId, response.arg0, byteArrayOf())
            }
            writePacket(output, CLSE, localId, ok.arg0, byteArrayOf())
        }
    }

    private data class Packet(val command: Int, val arg0: Int, val arg1: Int, val data: ByteArray)
    private fun readPacket(input: java.io.InputStream): Packet {
        val header = ByteArray(24); readFully(input, header)
        val b = ByteBuffer.wrap(header).order(ByteOrder.LITTLE_ENDIAN)
        val command = b.int; val arg0 = b.int; val arg1 = b.int
        val length = b.int; val checksum = b.int; val magic = b.int
        check(magic == command.inv() && length in 0..1048576) { "Invalid ADB packet" }
        val data = ByteArray(length); readFully(input, data)
        return Packet(command, arg0, arg1, data)
    }
    private fun readFully(input: java.io.InputStream, data: ByteArray) {
        var offset = 0
        while (offset < data.size) {
            val n = input.read(data, offset, data.size - offset)
            check(n > 0) { "ADB connection closed" }; offset += n
        }
    }
    private fun writePacket(out: java.io.OutputStream, command: Int, arg0: Int, arg1: Int, data: ByteArray) {
        val checksum = data.fold(0) { acc, byte -> acc + (byte.toInt() and 0xff) }
        val header = ByteBuffer.allocate(24).order(ByteOrder.LITTLE_ENDIAN)
            .putInt(command).putInt(arg0).putInt(arg1).putInt(data.size)
            .putInt(checksum).putInt(command.inv()).array()
        out.write(header); out.write(data); out.flush()
    }
    companion object {
        private const val CNXN = 0x4e584e43
        private const val AUTH = 0x48545541
        private const val OPEN = 0x4e45504f
        private const val OKAY = 0x59414b4f
        private const val WRTE = 0x45545257
        private const val CLSE = 0x45534c43
        private const val AUTH_TOKEN = 1
        private const val AUTH_SIGNATURE = 2
        private const val AUTH_PUBLIC_KEY = 3
    }
}

private object AdbKeyStore {
    private const val ALIAS = "jide_adb_rsa"
    fun keyPair(context: Context): java.security.KeyPair {
        val store = KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        val privateKey = store.getKey(ALIAS, null) as? java.security.PrivateKey
        val publicKey = store.getCertificate(ALIAS)?.publicKey
        if (privateKey != null && publicKey != null) return java.security.KeyPair(publicKey, privateKey)
        val start = Calendar.getInstance(); val end = Calendar.getInstance().apply { add(Calendar.YEAR, 20) }
        val spec = KeyPairGeneratorSpec.Builder(context).setAlias(ALIAS)
            .setSubject(X500Principal("CN=Jide ADB")).setSerialNumber(BigInteger.ONE)
            .setStartDate(start.time).setEndDate(end.time).build()
        val generator = KeyPairGenerator.getInstance("RSA", "AndroidKeyStore")
        generator.initialize(spec)
        return generator.generateKeyPair()
    }
    fun publicKey(encoded: ByteArray): ByteArray {
        val key = java.security.KeyFactory.getInstance("RSA")
            .generatePublic(java.security.spec.X509EncodedKeySpec(encoded)) as java.security.interfaces.RSAPublicKey
        val n = key.modulus
        val words = 64
        val n0inv = BigInteger.ONE.shiftLeft(32).subtract(n.mod(BigInteger.ONE.shiftLeft(32)).modInverse(BigInteger.ONE.shiftLeft(32)))
        val rr = BigInteger.ONE.shiftLeft(words * 64).mod(n)
        val data = ByteBuffer.allocate(4 + 4 + words * 4 + words * 4 + 4).order(ByteOrder.LITTLE_ENDIAN)
        data.putInt(words).putInt(n0inv.toInt())
        putLittleWords(data, n, words)
        putLittleWords(data, rr, words)
        data.putInt(key.publicExponent.toInt())
        val b64 = Base64.encodeToString(data.array(), Base64.NO_WRAP)
        return (b64 + " jide@android\u0000").toByteArray()
    }
    private fun putLittleWords(buffer: ByteBuffer, value: BigInteger, count: Int) {
        val bytes = value.toByteArray()
        for (i in 0 until count) {
            val index = bytes.size - 1 - i * 4
            var word = 0
            for (j in 0..3) {
                val pos = index - j
                if (pos >= 0) word = word or ((bytes[pos].toInt() and 0xff) shl (j * 8))
            }
            buffer.putInt(word)
        }
    }
}
