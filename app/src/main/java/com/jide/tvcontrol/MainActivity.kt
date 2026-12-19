package com.jide.tvcontrol

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.clickable
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.scale
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.launch

private val Bg = Color(0xFF080D18)
private val Panel = Color(0xFF121C2D)
private val Panel2 = Color(0xFF1A2940)
private val Cyan = Color(0xFF48E0D0)
private val Violet = Color(0xFF9A8CFF)
private val Muted = Color(0xFF8C9BB5)

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.statusBarColor = android.graphics.Color.rgb(8, 13, 24)
        window.navigationBarColor = android.graphics.Color.rgb(8, 13, 24)
        setContent { JideTheme { RemoteScreen() } }
    }
}

@Composable
private fun JideTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = Cyan, secondary = Violet, background = Bg,
            surface = Panel, onPrimary = Bg, onBackground = Color.White,
            onSurface = Color.White
        ),
        content = content
    )
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun RemoteScreen() {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val haptic = LocalHapticFeedback.current
    val prefs = remember { context.getSharedPreferences("tv_settings", 0) }
    val controller = remember { TvProtocolController(context) }
    val discovery = remember { TvDiscovery(context) }
    var brand by remember { mutableStateOf(runCatching { TvBrand.valueOf(prefs.getString("brand", "ANDROID_TV")!!) }.getOrDefault(TvBrand.ANDROID_TV)) }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var mac by remember { mutableStateOf(prefs.getString("mac", "").orEmpty()) }
    var port by remember { mutableStateOf(prefs.getString("port", "5555").orEmpty()) }
    var connected by remember { mutableStateOf(false) }
    var status by remember { mutableStateOf("Ready") }
    var scanning by remember { mutableStateOf(false) }
    var devices by remember { mutableStateOf(listOf<TvDevice>()) }
    var settingsOpen by remember { mutableStateOf(false) }
    var busyKey by remember { mutableStateOf(false) }
    var tvState by remember { mutableStateOf(prefs.getBoolean("tvState", false)) }
    val tokenKey = "token_${brand.name}"
    val token = prefs.getString(tokenKey, "").orEmpty()

    BackHandler(enabled = settingsOpen) { settingsOpen = false }

    DisposableEffect(controller) {
        controller.setConnectionListener { ok, message ->
            connected = ok
            status = message
            if (ok) prefs.edit().putBoolean("autoReconnect", true).apply()
            val newToken = controller.savedPairingToken()
            if (newToken.isNotBlank()) prefs.edit().putString(tokenKey, newToken).apply()
        }
        onDispose { controller.disconnect() }
    }

    LaunchedEffect(scanning) {
        if (scanning) discovery.discover().collectLatest { found ->
            if (devices.none { it.host == found.host && it.brand == found.brand }) devices = devices + found
        }
    }

    suspend fun connectNow() {
        if (host.isBlank()) { status = "Enter the TV IP address"; return }
        val device = TvDevice(brand.name.replace("_", " "), host.trim(), port.toIntOrNull() ?: when (brand) {
            TvBrand.LG_WEBOS -> 3001
            TvBrand.SAMSUNG_TIZEN -> 8002
            else -> 5555
        }, brand)
        prefs.edit().putString("host", host).putString("mac", mac)
            .putString("port", port).putString("brand", brand.name).apply()
        status = "Connecting…"
        runCatching { controller.connect(device, token) }
            .onFailure { status = "Connection failed: ${it.message}"; connected = false }
    }

    LaunchedEffect(Unit) {
        if (prefs.getBoolean("autoReconnect", false) && host.isNotBlank() && brand != TvBrand.IR_ONLY) connectNow()
    }

    fun togglePower() {
        if (busyKey) return
        val targetOn = !tvState
        tvState = targetOn
        prefs.edit().putBoolean("tvState", targetOn).apply()
        scope.launch {
            haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
            busyKey = true
            val result = runCatching {
                if (brand == TvBrand.IR_ONLY) {
                    controller.send(RemoteKey.POWER)
                } else if (targetOn) {
                    controller.powerOn(host, mac)
                } else {
                    controller.send(RemoteKey.POWER)
                }
            }
            result.onSuccess { status = if (targetOn) "Power on command sent" else "Power off command sent" }
                .onFailure {
                    status = "Power command failed: ${it.message}"
                    tvState = !targetOn
                    prefs.edit().putBoolean("tvState", !targetOn).apply()
                }
            delay(180)
            busyKey = false
        }
    }

    if (settingsOpen) {
        Column(
            Modifier.fillMaxSize().background(Bg).verticalScroll(rememberScrollState())
                .padding(horizontal = 16.dp, vertical = 18.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                IconButton(onClick = { settingsOpen = false }) {
                    Icon(Icons.Default.ArrowBack, "Back", tint = Color.White)
                }
                Text("NAMING / SETTINGS", color = Color.White, fontSize = 17.sp,
                    fontWeight = FontWeight.Bold, modifier = Modifier.weight(1f))
            }
            Text("Connection", color = Cyan, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            DevicePanel(
                brand, { brand = it; prefs.edit().putString("brand", it.name).apply() },
                host, { host = it }, mac, { mac = it }, port, { port = it },
                scanning, { scanning = it }, devices,
                { host = it.host; brand = it.brand; port = it.port.toString() },
                { scope.launch { connectNow() } }, { }
            )
            UniversalHubScreen(
                context = context,
                onTv = { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } },
                onPowerOn = { scope.launch { runCatching { controller.powerOn(host, mac) }.onFailure { status = it.message ?: "Power failed" } } },
                onAc = { protocol, state ->
                    scope.launch {
                        runCatching { UniversalIrHub(context).sendAc(protocol, state) }
                            .onFailure { status = "AC send failed: ${it.message}" }
                    }
                }
            )
            Text("Remote controls", color = Cyan, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            DPad(null) { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } }
            SideKeys(
                onKey = { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } },
                onPowerOn = { scope.launch { runCatching { controller.powerOn(host, mac) }.onFailure { status = it.message ?: "Power failed" } } }
            )
            MediaKeys(null) { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } }
            NumericPad(null) { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } }
            ColorKeys(null) { key -> scope.launch { runCatching { controller.send(key) }.onFailure { status = it.message ?: "Command failed" } } }
            Text(status, color = Muted, fontSize = 11.sp)
        }
    } else {
        BoxWithConstraints(
            Modifier.fillMaxSize().background(Brush.verticalGradient(listOf(Color(0xFF0D1729), Bg))),
            contentAlignment = Alignment.Center
        ) {
            val diameter = minOf(maxWidth * 0.68f, maxHeight * 0.56f)
            val interaction = remember { MutableInteractionSource() }
            val pressed by interaction.collectIsPressedAsState()
            val scale by animateFloatAsState(if (pressed) 0.94f else 1f, label = "power-pulse")
            Column(
                Modifier.fillMaxSize().padding(20.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.Center
            ) {
                if (brand == TvBrand.IR_ONLY) {
                    Text("Point at TV", color = Muted, fontSize = 11.sp, modifier = Modifier.padding(bottom = 14.dp))
                }
                Box(
                    Modifier.size(diameter).scale(scale)
                        .background(
                            Brush.radialGradient(
                                if (tvState) listOf(Color(0xFFFF8064), Color(0xFFE04435))
                                else listOf(Color(0xFF55E6D2), Color(0xFF087F83))
                            ), CircleShape
                        )
                        .border(2.dp, Color.White.copy(alpha = 0.16f), CircleShape)
                        .combinedClickable(
                            interactionSource = interaction,
                            indication = null,
                            onClick = { togglePower() },
                            onLongClick = { settingsOpen = true }
                        ),
                    contentAlignment = Alignment.Center
                ) {
                    Icon(
                        Icons.Default.PowerSettingsNew,
                        contentDescription = if (tvState) "Turn TV off" else "Turn TV on",
                        tint = Color.White,
                        modifier = Modifier.size(diameter * 0.38f)
                    )
                }
                Spacer(Modifier.height(24.dp))
                IconButton(
                    onClick = { settingsOpen = true },
                    modifier = Modifier.size(42.dp)
                ) {
                    Icon(Icons.Default.Settings, contentDescription = "Naming / Settings",
                        tint = Muted, modifier = Modifier.size(21.dp))
                }
            }
        }
    }
}

@Composable
private fun Header(connected: Boolean, status: String) {
    Row(Modifier.fillMaxWidth().padding(bottom = 12.dp), verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(44.dp).background(Brush.linearGradient(listOf(Cyan, Violet)), CircleShape), contentAlignment = Alignment.Center) {
            Icon(Icons.Default.Tv, null, tint = Bg, modifier = Modifier.size(25.dp))
        }
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Text("JIDE", fontSize = 21.sp, fontWeight = FontWeight.Black, color = Color.White, letterSpacing = 2.sp)
            Text("SMART TV REMOTE", fontSize = 10.sp, color = Muted, letterSpacing = 1.8.sp)
        }
        Row(
            Modifier.background(if (connected) Color(0xFF123A39) else Panel2, RoundedCornerShape(50))
                .padding(horizontal = 11.dp, vertical = 7.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Box(Modifier.size(7.dp).background(if (connected) Cyan else Muted, CircleShape))
            Spacer(Modifier.width(7.dp))
            Text(if (connected) "ONLINE" else "OFFLINE", fontSize = 10.sp, fontWeight = FontWeight.Bold, color = if (connected) Cyan else Muted)
        }
    }
    Text(status, fontSize = 12.sp, color = Muted, modifier = Modifier.padding(bottom = 8.dp))
}

@Composable
private fun DevicePanel(
    brand: TvBrand, onBrand: (TvBrand) -> Unit, host: String, onHost: (String) -> Unit,
    mac: String, onMac: (String) -> Unit, port: String, onPort: (String) -> Unit,
    scanning: Boolean, onScanning: (Boolean) -> Unit, devices: List<TvDevice>,
    onDevice: (TvDevice) -> Unit, onConnect: () -> Unit, onToggle: () -> Unit
) {
    val context = LocalContext.current
    val irPrefs = remember { context.getSharedPreferences("tv_settings", 0) }
    var selectedIrKey by remember { mutableStateOf(RemoteKey.POWER) }
    var irMenu by remember { mutableStateOf(false) }
    var irPattern by remember { mutableStateOf("") }
    var irCarrier by remember { mutableStateOf("38000") }
    var expanded by remember { mutableStateOf(true) }
    Card(colors = CardDefaults.cardColors(containerColor = Panel.copy(alpha = .94f)), shape = RoundedCornerShape(22.dp)) {
        Column(Modifier.fillMaxWidth().padding(14.dp), verticalArrangement = Arrangement.spacedBy(9.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Icon(Icons.Default.Router, null, tint = Cyan)
                Spacer(Modifier.width(8.dp))
                Text("DEVICE & PAIRING", fontWeight = FontWeight.Bold, fontSize = 12.sp, letterSpacing = 1.sp, modifier = Modifier.weight(1f))
                TextButton(onClick = { expanded = !expanded }) { Text(if (expanded) "Hide" else "Setup") }
            }
            if (expanded) {
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    TvBrand.values().forEach { option ->
                        val label = when (option) {
                            TvBrand.ANDROID_TV -> "Android TV"
                            TvBrand.LG_WEBOS -> "LG"
                            TvBrand.SAMSUNG_TIZEN -> "Samsung"
                            TvBrand.IR_ONLY -> "IR"
                        }
                        FilterChip(selected = brand == option, onClick = { onBrand(option) }, label = { Text(label, fontSize = 11.sp) })
                    }
                }
                OutlinedTextField(host, onHost, Modifier.fillMaxWidth(), label = { Text("TV IP address / hostname") }, singleLine = true)
                OutlinedTextField(mac, onMac, Modifier.fillMaxWidth(), label = { Text("MAC address (Wake-on-LAN)") }, singleLine = true)
                OutlinedTextField(port, onPort, Modifier.fillMaxWidth(), label = { Text("Port (ADB 5555 / LG 3001 / Samsung 8002)") }, singleLine = true)
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedButton(onClick = { onScanning(!scanning) }, modifier = Modifier.weight(1f)) {
                        Icon(Icons.Default.Search, null, modifier = Modifier.size(16.dp)); Spacer(Modifier.width(5.dp))
                        Text(if (scanning) "Scanning…" else "Discover")
                    }
                    Button(onClick = onConnect, modifier = Modifier.weight(1f)) {
                        Icon(Icons.Default.Link, null, modifier = Modifier.size(16.dp)); Spacer(Modifier.width(5.dp))
                        Text("Pair / Connect")
                    }
                }
                devices.forEach { device ->
                    TextButton(onClick = { onDevice(device) }, modifier = Modifier.fillMaxWidth()) {
                        Text("${device.name}  •  ${device.host}  •  ${device.brand.name}", fontSize = 11.sp)
                    }
                }
                Spacer(Modifier.height(5.dp))
                Text("IR FALLBACK CODES", color = Cyan, fontSize = 11.sp, fontWeight = FontWeight.Bold, letterSpacing = 1.sp)
                Box {
                    OutlinedButton(onClick = { irMenu = true }) { Text("Button: ${selectedIrKey.name}") }
                    DropdownMenu(expanded = irMenu, onDismissRequest = { irMenu = false }) {
                        RemoteKey.values().forEach { key ->
                            DropdownMenuItem(text = { Text(key.name) }, onClick = {
                                selectedIrKey = key
                                irPattern = irPrefs.getString("ir_${key.name}", "").orEmpty()
                                irMenu = false
                            })
                        }
                    }
                }
                OutlinedTextField(irCarrier, { irCarrier = it }, Modifier.fillMaxWidth(),
                    label = { Text("IR carrier frequency (Hz)") }, singleLine = true)
                OutlinedTextField(irPattern, { irPattern = it }, Modifier.fillMaxWidth(),
                    label = { Text("Raw pulse timings (µs, comma-separated)") },
                    supportingText = { Text("Learned mark/space sequence for the selected button") })
                Button(onClick = {
                    val frequency = irCarrier.toIntOrNull()
                    val timings = irPattern.split(Regex("[,\\s]+")).filter { it.isNotBlank() }.mapNotNull { it.toIntOrNull() }
                    if (frequency != null && frequency in 20000..60000 && timings.isNotEmpty() && timings.size % 2 == 0 && timings.all { it in 1..100000 }) {
                        irPrefs.edit().putInt("ir_carrier", frequency).putString("ir_${selectedIrKey.name}", irPattern).apply()
                    }
                }, modifier = Modifier.fillMaxWidth()) { Text("SAVE IR CODE") }
            }
        }
    }
}

@Composable
private fun DPad(busy: String?, onKey: (RemoteKey) -> Unit) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text("NAVIGATION", fontSize = 11.sp, color = Muted, letterSpacing = 1.5.sp, modifier = Modifier.padding(bottom = 8.dp))
        Box(Modifier.size(248.dp).background(Brush.radialGradient(listOf(Color(0xFF263B59), Color(0xFF111C2E))), CircleShape)
            .border(1.dp, Color(0xFF39516F), CircleShape), contentAlignment = Alignment.Center) {
            Box(Modifier.size(166.dp).background(Color(0xFF0B1423), CircleShape).border(1.dp, Color(0xFF31445F), CircleShape))
            RemoteButton(Icons.Default.KeyboardArrowUp, "UP", busy == RemoteKey.UP.name, Modifier.align(Alignment.TopCenter).padding(top = 12.dp)) { onKey(RemoteKey.UP) }
            RemoteButton(Icons.Default.KeyboardArrowDown, "DOWN", busy == RemoteKey.DOWN.name, Modifier.align(Alignment.BottomCenter).padding(bottom = 12.dp)) { onKey(RemoteKey.DOWN) }
            RemoteButton(Icons.Default.KeyboardArrowLeft, "LEFT", busy == RemoteKey.LEFT.name, Modifier.align(Alignment.CenterStart).padding(start = 12.dp)) { onKey(RemoteKey.LEFT) }
            RemoteButton(Icons.Default.KeyboardArrowRight, "RIGHT", busy == RemoteKey.RIGHT.name, Modifier.align(Alignment.CenterEnd).padding(end = 12.dp)) { onKey(RemoteKey.RIGHT) }
            RemoteButton(Icons.Default.Circle, "OK", busy == RemoteKey.OK.name, Modifier.size(76.dp).align(Alignment.Center), true) { onKey(RemoteKey.OK) }
        }
    }
}

@Composable
private fun SideKeys(onKey: (RemoteKey) -> Unit, onPowerOn: () -> Unit) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        RemoteButton(Icons.Default.PowerSettingsNew, "POWER OFF", false, Modifier.weight(1f), accent = Color(0xFFFF647C)) { onKey(RemoteKey.POWER) }
        RemoteButton(Icons.Default.Power, "POWER ON", false, Modifier.weight(1f), accent = Cyan) { onPowerOn() }
        RemoteButton(Icons.Default.VolumeDown, "VOL −", false, Modifier.weight(1f)) { onKey(RemoteKey.VOLUME_DOWN) }
        RemoteButton(Icons.Default.VolumeOff, "MUTE", false, Modifier.weight(1f)) { onKey(RemoteKey.MUTE) }
        RemoteButton(Icons.Default.VolumeUp, "VOL +", false, Modifier.weight(1f)) { onKey(RemoteKey.VOLUME_UP) }
    }
    Spacer(Modifier.height(8.dp))
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        RemoteButton(Icons.Default.Home, "HOME", false, Modifier.weight(1f)) { onKey(RemoteKey.HOME) }
        RemoteButton(Icons.Default.ArrowBack, "BACK", false, Modifier.weight(1f)) { onKey(RemoteKey.BACK) }
        RemoteButton(Icons.Default.Menu, "MENU", false, Modifier.weight(1f)) { onKey(RemoteKey.MENU) }
        RemoteButton(Icons.Default.Input, "SOURCE", false, Modifier.weight(1f)) { onKey(RemoteKey.INPUT) }
    }
    Spacer(Modifier.height(8.dp))
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        RemoteButton(Icons.Default.KeyboardArrowUp, "CH +", false, Modifier.weight(1f)) { onKey(RemoteKey.CHANNEL_UP) }
        RemoteButton(Icons.Default.KeyboardArrowDown, "CH −", false, Modifier.weight(1f)) { onKey(RemoteKey.CHANNEL_DOWN) }
    }
}

@Composable
private fun MediaKeys(busy: String?, onKey: (RemoteKey) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text("PLAYBACK", fontSize = 11.sp, color = Muted, letterSpacing = 1.5.sp)
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            RemoteButton(Icons.Default.FastRewind, "REW", busy == RemoteKey.REWIND.name, Modifier.weight(1f)) { onKey(RemoteKey.REWIND) }
            RemoteButton(Icons.Default.Stop, "STOP", busy == RemoteKey.STOP.name, Modifier.weight(1f)) { onKey(RemoteKey.STOP) }
            RemoteButton(Icons.Default.Pause, "PAUSE", busy == RemoteKey.PAUSE.name, Modifier.weight(1f)) { onKey(RemoteKey.PAUSE) }
            RemoteButton(Icons.Default.PlayArrow, "PLAY", busy == RemoteKey.PLAY.name, Modifier.weight(1f)) { onKey(RemoteKey.PLAY) }
            RemoteButton(Icons.Default.FastForward, "FF", busy == RemoteKey.FAST_FORWARD.name, Modifier.weight(1f)) { onKey(RemoteKey.FAST_FORWARD) }
        }
    }
}

@Composable
private fun NumericPad(busy: String?, onKey: (RemoteKey) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text("KEYPAD", fontSize = 11.sp, color = Muted, letterSpacing = 1.5.sp)
        (1..9).toList().chunked(3).forEach { row ->
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                row.forEach { number ->
                    val key = RemoteKey.valueOf("DIGIT_$number")
                    NumberButton(number.toString(), busy == key.name, Modifier.weight(1f)) { onKey(key) }
                }
            }
        }
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Spacer(Modifier.weight(1f))
            NumberButton("0", busy == RemoteKey.DIGIT_0.name, Modifier.weight(1f)) { onKey(RemoteKey.DIGIT_0) }
            Spacer(Modifier.weight(1f))
        }
    }
}

@Composable
private fun ColorKeys(busy: String?, onKey: (RemoteKey) -> Unit) {
    Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Text("QUICK ACCESS", fontSize = 11.sp, color = Muted, letterSpacing = 1.5.sp)
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            listOf(
                Triple("RED", RemoteKey.RED, Color(0xFFFF5964)),
                Triple("GREEN", RemoteKey.GREEN, Color(0xFF43D69B)),
                Triple("YELLOW", RemoteKey.YELLOW, Color(0xFFFFD166)),
                Triple("BLUE", RemoteKey.BLUE, Color(0xFF579BFF))
            ).forEach { (label, key, color) ->
                Box(Modifier.weight(1f).height(44.dp).background(color.copy(alpha = .16f), RoundedCornerShape(13.dp))
                    .border(1.dp, color.copy(alpha = .55f), RoundedCornerShape(13.dp))
                    .clickable { onKey(key) }, contentAlignment = Alignment.Center) {
                    Text(label, color = color, fontSize = 10.sp, fontWeight = FontWeight.Black)
                }
            }
        }
    }
}

@Composable
private fun NumberButton(label: String, active: Boolean, modifier: Modifier, onClick: () -> Unit) {
    val scale by animateFloatAsState(if (active) .94f else 1f, label = "numberPress")
    Box(modifier.height(46.dp).scale(scale).background(if (active) Color(0xFF24445A) else Panel2, RoundedCornerShape(14.dp))
        .border(1.dp, Color(0xFF314761), RoundedCornerShape(14.dp)).clickable(onClick = onClick),
        contentAlignment = Alignment.Center) {
        Text(label, fontSize = 18.sp, fontWeight = FontWeight.SemiBold)
    }
}

@Composable
private fun RemoteButton(
    icon: androidx.compose.ui.graphics.vector.ImageVector,
    label: String,
    active: Boolean,
    modifier: Modifier = Modifier,
    primary: Boolean = false,
    accent: Color = Cyan,
    onClick: () -> Unit
) {
    val scale by animateFloatAsState(if (active) .91f else 1f, label = "remotePress")
    Column(modifier.scale(scale).heightIn(min = 54.dp).background(
        if (primary) Brush.linearGradient(listOf(Cyan, Violet)) else Brush.linearGradient(listOf(Panel2, Panel)),
        RoundedCornerShape(16.dp)
    ).border(1.dp, if (primary) Color.Transparent else Color(0xFF2C405A), RoundedCornerShape(16.dp))
        .clickable(onClick = onClick).padding(horizontal = 7.dp, vertical = 8.dp),
        horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.Center) {
        Icon(icon, null, tint = if (primary) Bg else accent, modifier = Modifier.size(if (primary) 27.dp else 22.dp))
        if (label.isNotBlank()) Text(label, color = if (primary) Bg else Color(0xFFB7C5DA), fontSize = 8.sp, fontWeight = FontWeight.Bold, maxLines = 1)
    }
}
