package com.jide.tvcontrol

import android.content.Context
import android.hardware.ConsumerIrManager
import android.net.wifi.WifiManager
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Socket
import java.util.Locale

data class TvSettings(
    val host: String,
    val mac: String,
    val tcpPort: Int,
    val powerOnHex: String,
    val powerOffHex: String,
    val irCarrierHz: Int,
    val irOnPattern: String,
    val irOffPattern: String
)

class TvCommandDispatcher(private val context: Context) {
    fun powerOn(s: TvSettings): String {
        val outcomes = mutableListOf<String>()
        if (s.mac.isNotBlank()) {
            runCatching { sendWakeOnLan(s.mac); outcomes += "Wake-on-LAN sent" }
                .onFailure { outcomes += "Wake-on-LAN: ${it.message}" }
        }
        runCatching { sendTcp(s.host, s.tcpPort, s.powerOnHex); outcomes += "TCP power-on sent" }
            .onFailure { if (s.powerOnHex.isNotBlank()) outcomes += "TCP: ${it.message}" }
        runCatching { sendIr(s.irCarrierHz, s.irOnPattern); outcomes += "IR power-on sent" }
            .onFailure { if (s.irOnPattern.isNotBlank()) outcomes += "IR: ${it.message}" }
        check(outcomes.isNotEmpty()) { "Configure at least one power-on method." }
        return outcomes.joinToString("\n")
    }

    fun powerOff(s: TvSettings): String {
        val outcomes = mutableListOf<String>()
        runCatching { sendTcp(s.host, s.tcpPort, s.powerOffHex); outcomes += "TCP power-off sent" }
            .onFailure { if (s.powerOffHex.isNotBlank()) outcomes += "TCP: ${it.message}" }
        runCatching { sendIr(s.irCarrierHz, s.irOffPattern); outcomes += "IR power-off sent" }
            .onFailure { if (s.irOffPattern.isNotBlank()) outcomes += "IR: ${it.message}" }
        check(outcomes.isNotEmpty()) { "Configure a TCP power-off command or IR pattern." }
        return outcomes.joinToString("\n")
    }

    private fun sendWakeOnLan(macText: String) {
        val hex = macText.replace(":", "").replace("-", "").replace(".", "")
        require(hex.matches(Regex("(?i)[0-9a-f]{12}"))) { "Invalid MAC address" }
        val mac = hex.chunked(2).map { it.toInt(16).toByte() }
        val packet = ByteArray(102)
        for (i in 0 until 6) packet[i] = 0xff.toByte()
        for (i in 0 until 16) mac.forEachIndexed { j, b -> packet[6 + i * 6 + j] = b }
        val wifi = context.applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
        val lock = wifi.createMulticastLock("jide-wol").apply { setReferenceCounted(false); acquire() }
        try {
            DatagramSocket().use { socket ->
                socket.broadcast = true
                val target = InetAddress.getByName("255.255.255.255")
                socket.send(DatagramPacket(packet, packet.size, target, 9))
            }
        } finally {
            if (lock.isHeld) lock.release()
        }
    }

    private fun sendTcp(host: String, port: Int, hex: String) {
        if (hex.isBlank()) return
        require(host.isNotBlank()) { "TV IP/hostname is empty" }
        require(port in 1..65535) { "TCP port must be 1..65535" }
        val bytes = parseHex(hex)
        Socket().use { socket ->
            socket.connect(InetSocketAddress(host, port), 2500)
            socket.soTimeout = 2500
            socket.getOutputStream().write(bytes)
            socket.getOutputStream().flush()
        }
    }

    private fun sendIr(carrierHz: Int, patternText: String) {
        if (patternText.isBlank()) return
        val ir = context.getSystemService(Context.CONSUMER_IR_SERVICE) as? ConsumerIrManager
            ?: error("This device has no IR blaster")
        check(ir.hasIrEmitter()) { "This device has no IR emitter" }
        require(carrierHz in 20000..60000) { "IR carrier must be 20000..60000 Hz" }
        val pattern = patternText.split(Regex("[,\\s]+")).filter { it.isNotBlank() }.map {
            it.toIntOrNull() ?: error("IR pattern must contain pulse durations in microseconds")
        }.toIntArray()
        require(pattern.isNotEmpty() && pattern.size % 2 == 0) { "IR pattern must contain an even number of durations" }
        require(pattern.all { it in 1..100000 }) { "IR durations must be 1..100000 microseconds" }
        ir.transmit(carrierHz, pattern)
    }

    private fun parseHex(text: String): ByteArray {
        val clean = text.replace(Regex("0x", RegexOption.IGNORE_CASE), "")
            .replace(Regex("[^0-9a-fA-F]"), "")
        require(clean.isNotEmpty() && clean.length % 2 == 0) { "Enter an even number of hexadecimal digits" }
        return clean.chunked(2).map { it.toInt(16).toByte() }.toByteArray()
    }
}
