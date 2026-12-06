package io.github.sjkakwb02.s3trican.api

/** Reserved for a future HTTPS release service. Not wired to the current UI. */
data class FirmwareRelease(
    val schemaVersion: Int,
    val board: String,
    val version: String,
    val artifact: String,
    val size: Long,
    val sha256: String,
)

/** Future implementations must verify release authenticity before calling local OTA. */
interface FirmwareUpdateRepository {
    suspend fun availableRelease(): FirmwareRelease?
    suspend fun install(release: FirmwareRelease, onProgress: (bytesSent: Long) -> Unit)
}
