package `is`.xyz.mpv

/**
 * Lightweight standalone JNI bridge to `libdovi` (`libthemby_dovi.so`).
 *
 * Intentionally independent of `libmpv.so` so ExoPlayer/Media3 can inspect and convert
 * Dolby Vision Profile 7 RPU NAL units (type 62) to Profile 8.1 without initializing mpv.
 */
object DoviLib {
    const val EL_TYPE_NONE: Int = 0
    const val EL_TYPE_MEL: Int = 1
    const val EL_TYPE_FEL: Int = 2

    private val loaded: Boolean =
        try {
            System.loadLibrary("themby_dovi")
            nativeVersion() > 0
        } catch (_: Throwable) {
            false
        }

    fun isAvailable(): Boolean = loaded

    /**
     * Parses a single HEVC UNSPEC62 (RPU) NAL unit (starting with the 2-byte NAL header,
     * without start code or length prefix) and returns `[guessedProfile, elType]`, or null.
     */
    fun parseRpuInfo(
        unspec62Nalu: ByteArray,
        offset: Int = 0,
        length: Int = unspec62Nalu.size - offset,
    ): IntArray? {
        if (!loaded) return null
        return nativeParseRpuInfo(unspec62Nalu, offset, length)
    }

    /**
     * Converts a Profile 7 HEVC UNSPEC62 (RPU) NAL unit to Profile 8.1 (mode 2).
     * Returns the rewritten UNSPEC62 NAL unit bytes (including the 2-byte NAL header),
     * or null if unavailable, invalid, or not Profile 7.
     */
    fun convertRpuToProfile81(
        unspec62Nalu: ByteArray,
        offset: Int = 0,
        length: Int = unspec62Nalu.size - offset,
    ): ByteArray? {
        if (!loaded) return null
        return nativeConvertRpuToProfile81(unspec62Nalu, offset, length)
    }

    @JvmStatic
    private external fun nativeVersion(): Int

    @JvmStatic
    private external fun nativeParseRpuInfo(
        nalu: ByteArray,
        offset: Int,
        length: Int,
    ): IntArray?

    @JvmStatic
    private external fun nativeConvertRpuToProfile81(
        nalu: ByteArray,
        offset: Int,
        length: Int,
    ): ByteArray?
}
