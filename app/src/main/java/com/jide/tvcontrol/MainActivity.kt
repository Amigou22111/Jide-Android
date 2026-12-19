package com.jide.tvcontrol

import android.app.Activity
import android.os.Bundle
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private val executor = Executors.newSingleThreadExecutor()
    private val fields = linkedMapOf<String, EditText>()
    private lateinit var status: TextView
    private val prefs by lazy { getSharedPreferences("tv_settings", MODE_PRIVATE) }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(20, 20, 20, 20)
            setBackgroundColor(0xff101522.toInt())
        }
        val scroll = ScrollView(this)
        val content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        scroll.addView(content)
        root.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))

        content.addView(label("JIDE TV CONTROL", 26f, 0xfff4f7ff.toInt()))
        content.addView(label("Network + IR power controller", 14f, 0xff9eabc5.toInt()))
        field(content, "TV IP / hostname", "host", "")
        field(content, "TV MAC address (Wake-on-LAN)", "mac", "")
        field(content, "TCP port", "port", "55000")
        field(content, "Power ON TCP bytes (hex)", "onHex", "")
        field(content, "Power OFF TCP bytes (hex)", "offHex", "")
        field(content, "IR carrier (Hz)", "carrier", "38000")
        field(content, "IR ON pattern (microseconds, comma-separated)", "irOn", "")
        field(content, "IR OFF pattern (microseconds, comma-separated)", "irOff", "")

        val actions = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        actions.addView(actionButton("POWER ON") { runCommand(true) }, LinearLayout.LayoutParams(0, 54, 1f).apply { marginEnd = 8 })
        actions.addView(actionButton("POWER OFF") { runCommand(false) }, LinearLayout.LayoutParams(0, 54, 1f))
        content.addView(actions)
        content.addView(actionButton("SAVE SETTINGS") { saveSettings(); show("Settings saved") })
        status = label("Ready. Configure your TV connection and commands.", 14f, 0xffc9d2e8.toInt())
        status.setPadding(0, 18, 0, 18)
        content.addView(status)
        setContentView(root)
        loadSettings()
    }

    private fun field(parent: LinearLayout, title: String, key: String, default: String) {
        parent.addView(label(title, 13f, 0xffc9d2e8.toInt()))
        val input = EditText(this).apply {
            textSize = 14f
            singleLine = true
            setTextColor(0xfff4f7ff.toInt())
            setHintTextColor(0xff77839c.toInt())
            setHint(default)
            setPadding(12, 8, 12, 8)
            setBackgroundColor(0xff202a3d.toInt())
            setText(prefs.getString(key, default))
        }
        fields[key] = input
        parent.addView(input, LinearLayout.LayoutParams(-1, 48).apply { bottomMargin = 10 })
    }

    private fun label(text: String, size: Float, color: Int) = TextView(this).apply {
        this.text = text
        textSize = size
        setTextColor(color)
        setPadding(0, 8, 0, 8)
    }

    private fun actionButton(text: String, action: () -> Unit) = Button(this).apply {
        this.text = text
        isAllCaps = false
        setOnClickListener { action() }
    }

    private fun values(): TvSettings = TvSettings(
        host = value("host"),
        mac = value("mac"),
        tcpPort = value("port").toIntOrNull() ?: 55000,
        powerOnHex = value("onHex"),
        powerOffHex = value("offHex"),
        irCarrierHz = value("carrier").toIntOrNull() ?: 38000,
        irOnPattern = value("irOn"),
        irOffPattern = value("irOff")
    )

    private fun value(key: String) = fields[key]?.text?.toString()?.trim().orEmpty()

    private fun saveSettings() {
        prefs.edit().apply {
            fields.forEach { (key, edit) -> putString(key, edit.text.toString()) }
        }.apply()
    }

    private fun loadSettings() {
        fields.forEach { (key, edit) -> if (edit.text.isNullOrEmpty()) edit.setText(prefs.getString(key, "")) }
    }

    private fun runCommand(on: Boolean) {
        saveSettings()
        show("Sending power ${if (on) "ON" else "OFF"}…")
        val settings = runCatching { values() }.getOrElse { show(it.message ?: "Invalid settings"); return }
        executor.execute {
            val result = runCatching {
                val dispatcher = TvCommandDispatcher(applicationContext)
                if (on) dispatcher.powerOn(settings) else dispatcher.powerOff(settings)
            }
            runOnUiThread { show(result.getOrElse { "Failed: ${it.message}" }) }
        }
    }

    private fun show(message: String) { status.text = message }

    override fun onDestroy() {
        executor.shutdown()
        super.onDestroy()
    }
}
