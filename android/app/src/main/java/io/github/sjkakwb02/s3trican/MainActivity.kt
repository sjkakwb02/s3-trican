package io.github.sjkakwb02.s3trican

import android.app.Activity
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import android.os.Bundle
import android.text.InputType
import android.view.WindowManager
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.Spinner
import android.widget.TextView
import io.github.sjkakwb02.s3trican.api.ChannelConfig
import io.github.sjkakwb02.s3trican.api.DeviceApi
import io.github.sjkakwb02.s3trican.api.DeviceStatus
import java.util.concurrent.Executors
import java.util.concurrent.RejectedExecutionException

/** Initial manual-connect screen; no background service or automatic vehicle control. */
class MainActivity : Activity() {
    private val worker = Executors.newSingleThreadExecutor()
    private val rates = listOf(125000, 250000, 500000, 1000000)
    private val enabled = mutableListOf<CheckBox>()
    private val bitrates = mutableListOf<Spinner>()
    private val buttons = mutableListOf<Button>()
    private lateinit var token: EditText
    private lateinit var output: TextView
    private var connected = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_SECURE)
        val content = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(32, 32, 32, 32) }
        setContentView(ScrollView(this).apply { addView(content) })
        content.addView(TextView(this).apply {
            text = "S3TriCAN\n先在系统设置连接设备 Wi-Fi，再输入 USB 控制台中的令牌。\nConnect to device Wi-Fi first. Listen-only bench research."
        })
        token = EditText(this).apply {
            hint = "API token"
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_PASSWORD
            isSaveEnabled = false
            importantForAutofill = android.view.View.IMPORTANT_FOR_AUTOFILL_NO_EXCLUDE_DESCENDANTS
        }
        content.addView(token)
        repeat(3) { bus ->
            val check = CheckBox(this).apply { text = "CAN$bus · Listen only / 仅监听"; isEnabled = false }
            val spinner = Spinner(this).apply {
                adapter = ArrayAdapter(this@MainActivity, android.R.layout.simple_spinner_dropdown_item, rates)
                setSelection(2)
                isEnabled = false
            }
            enabled.add(check)
            bitrates.add(spinner)
            content.addView(check)
            content.addView(spinner)
        }
        val refresh = Button(this).apply { text = "Connect / Refresh · 连接 / 刷新" }
        val apply = Button(this).apply { text = "Apply capture settings · 应用监听配置"; isEnabled = false }
        buttons.addAll(listOf(refresh, apply))
        content.addView(refresh)
        content.addView(apply)
        output = TextView(this)
        content.addView(output)
        refresh.setOnClickListener { execute { it.status() } }
        apply.setOnClickListener {
            val config = (0..2).map { bus -> ChannelConfig(bus, enabled[bus].isChecked, rates[bitrates[bus].selectedItemPosition]) }
            execute { it.configure(config) }
        }
    }

    private fun execute(operation: (DeviceApi) -> DeviceStatus) {
        val connectivity = getSystemService(ConnectivityManager::class.java)
        val network = connectivity.allNetworks.firstOrNull {
            connectivity.getNetworkCapabilities(it)?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true
        }
        if (network == null) { output.text = "请先连接设备 Wi-Fi / Connect to device Wi-Fi first"; return }
        val secret = token.text.toString().trim()
        setBusy(true)
        try {
            worker.execute {
                val result = runCatching { operation(DeviceApi(network, secret)) }
                runOnUiThread {
                    if (!isDestroyed && !isFinishing) {
                        result.onSuccess { status ->
                            connected = true
                            status.channels.forEach {
                                enabled[it.config.bus].isChecked = it.config.enabled
                                bitrates[it.config.bus].setSelection(rates.indexOf(it.config.bitrate).coerceAtLeast(0))
                            }
                            output.text = buildString {
                                append("${status.board} · ${status.version}\n")
                                status.channels.forEach {
                                    append("CAN${it.config.bus}: active=${it.active}, RX=${it.received}, overrun=${it.overruns}, error=${it.lastError}\n")
                                }
                                status.parkingGuard?.let {
                                    append("Parking observation / 泊车观测: ${it.reason}, pause=${it.pauseRequested}, fresh=${it.fresh}\n")
                                    append("Experimental mapping / 实验映射; validated=${it.mappingValidated}, checksum=${it.checksumVerified}\n")
                                }
                            }
                        }.onFailure { connected = false; output.text = it.message ?: "Connection failed" }
                        setBusy(false)
                    }
                }
            }
        } catch (_: RejectedExecutionException) { setBusy(false) }
    }

    private fun setBusy(busy: Boolean) {
        buttons[0].isEnabled = !busy
        buttons[1].isEnabled = !busy && connected
        token.isEnabled = !busy
        enabled.forEach { it.isEnabled = !busy && connected }
        bitrates.forEach { it.isEnabled = !busy && connected }
    }

    override fun onDestroy() {
        worker.shutdownNow()
        super.onDestroy()
    }
}
