package io.github.sjkakwb02.s3trican.api

import android.net.Network
import org.json.JSONArray
import org.json.JSONObject
import java.io.IOException
import java.io.ByteArrayOutputStream
import java.net.HttpURLConnection
import java.net.URL

data class ChannelConfig(val bus: Int, val enabled: Boolean, val bitrate: Int)
data class ChannelStatus(
    val config: ChannelConfig,
    val active: Boolean,
    val received: String,
    val overruns: Long,
    val lastError: Int,
)
data class ParkingGuardStatus(
    val sourceBus: Int,
    val rawState: Int,
    val fresh: Boolean,
    val pauseRequested: Boolean,
    val reason: String,
    val mappingValidated: Boolean,
    val checksumVerified: Boolean,
)
data class DeviceStatus(
    val board: String,
    val version: String,
    val bootId: Long,
    val channels: List<ChannelStatus>,
    val parkingGuard: ParkingGuardStatus? = null,
)

/** Blocking transport. Call on a worker; token is held in memory only. */
class DeviceApi(private val network: Network, private val token: String) {
    init { require(token.matches(Regex("[0-9a-f]{48}"))) { "Invalid API token / 令牌格式错误" } }

    fun status(): DeviceStatus = parseStatus(request("GET", "/api/v1/status"))

    /** Select a passive source only; never enables vehicle control or CAN transmission. */
    fun configureParkingSource(sourceBus: Int): DeviceStatus {
        require(sourceBus in -1..2)
        return parseStatus(request("PUT", "/api/v1/parking-guard",
            JSONObject().put("source_bus", sourceBus).toString()))
    }

    fun configure(channels: List<ChannelConfig>): DeviceStatus {
        require(channels.size == 3 && channels.map { it.bus }.toSet() == setOf(0, 1, 2))
        val array = JSONArray()
        channels.forEach { channel ->
            require(channel.bitrate in setOf(125000, 250000, 500000, 1000000))
            array.put(JSONObject().put("bus", channel.bus).put("enabled", channel.enabled)
                .put("bitrate", channel.bitrate))
        }
        return parseStatus(request("PUT", "/api/v1/config", JSONObject().put("channels", array).toString()))
    }

    private fun request(method: String, path: String, body: String? = null): JSONObject {
        // Explicit Wi-Fi Network avoids routing the device request through mobile data.
        val connection = network.openConnection(URL("http://192.168.4.1$path")) as HttpURLConnection
        try {
            connection.connectTimeout = 5_000
            connection.readTimeout = 10_000
            connection.instanceFollowRedirects = false
            connection.requestMethod = method
            connection.setRequestProperty("Authorization", "Bearer $token")
            if (body != null) {
                val bytes = body.toByteArray(Charsets.UTF_8)
                connection.doOutput = true
                connection.setRequestProperty("Content-Type", "application/json")
                connection.setFixedLengthStreamingMode(bytes.size)
                connection.outputStream.use { it.write(bytes) }
            }
            val code = connection.responseCode
            val stream = if (code in 200..299) connection.inputStream else connection.errorStream
            val text = stream?.use {
                val output = ByteArrayOutputStream()
                val buffer = ByteArray(2_048)
                while (true) {
                    val count = it.read(buffer)
                    if (count < 0) break
                    if (output.size() + count > 65_536) throw IOException("Response too large")
                    output.write(buffer, 0, count)
                }
                output.toString("UTF-8")
            }.orEmpty()
            if (code !in 200..299) throw IOException("HTTP $code: $text")
            return JSONObject(text)
        } finally {
            connection.disconnect()
        }
    }

    private fun parseStatus(json: JSONObject): DeviceStatus {
        require(json.getInt("api_version") == 1) { "Unsupported device API" }
        require(json.getString("board") == "s3-trican-rev-a") { "Board mismatch" }
        require(!json.getBoolean("tx_supported")) { "Unexpected transmit-capable firmware" }
        val array = json.getJSONArray("channels")
        val channels = (0 until array.length()).map { index ->
            val channel = array.getJSONObject(index)
            require(channel.getString("mode") == "listen_only")
            ChannelStatus(
                ChannelConfig(channel.getInt("bus"), channel.getBoolean("enabled"), channel.getInt("bitrate")),
                channel.getBoolean("active"), channel.getString("received"),
                channel.getLong("rx_overruns"), channel.getInt("last_error"),
            )
        }
        require(channels.size == 3 && channels.map { it.config.bus }.toSet() == setOf(0, 1, 2))
        val guard = json.optJSONObject("parking_guard")?.let {
            ParkingGuardStatus(it.getInt("source_bus"), it.getInt("raw_state"),
                it.getBoolean("fresh"), it.getBoolean("pause_requested"), it.getString("reason"),
                it.getBoolean("mapping_validated"), it.getBoolean("checksum_verified"))
        }
        return DeviceStatus(json.getString("board"), json.getString("version"), json.getLong("boot_id"), channels, guard)
    }
}
