package com.mw2.recomp

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File
import java.io.RandomAccessFile
import java.security.MessageDigest

/**
 * The disc image's check in the setup (DiscCheck, DiscHash): every title's
 * supported disc, the two layouts an image of it may have, an image whose
 * files run past its end, the SHA-256 read as it goes, and the verdicts kept.
 * The images are made here, a small disc (XDVDFS) with a folder in it: a
 * console's disc is the player's and no test's fixture.
 */
class DiscCheckTest {
    @get:Rule
    val folder = TemporaryFolder()

    private val sector = 2048

    private fun put(image: ByteArray, at: Int, value: Int) {
        for (i in 0 until 4) image[at + i] = (value shr (8 * i)).toByte()
    }

    /** One entry of a folder's table at [at]: the next entry (by its offset; 0 for none), where it is, its size and whether it is a folder. */
    private fun entry(image: ByteArray, at: Int, next: Int, name: String, start: Int, size: Int, isFolder: Boolean) {
        image[at] = 0
        image[at + 1] = 0
        image[at + 2] = (next / 4).toByte()
        image[at + 3] = ((next / 4) shr 8).toByte()
        put(image, at + 4, start)
        put(image, at + 8, size)
        image[at + 12] = if (isFolder) 0x10 else 0x80.toByte()
        image[at + 13] = name.length.toByte()
        name.toByteArray(Charsets.ISO_8859_1).copyInto(image, at + 14)
    }

    /**
     * A disc of the game partition alone: at its root default.xex (one
     * sector, at sector 48) and the folder zone (its table at sector 49),
     * in which common.ff is the last thing on the disc (four sectors, from
     * sector 50).
     */
    private fun disc(): ByteArray {
        val image = ByteArray(54 * sector)
        DiscImage.MAGIC.copyInto(image, 32 * sector)
        put(image, 32 * sector + DiscImage.MAGIC.size, 40)
        put(image, 32 * sector + DiscImage.MAGIC.size + 4, sector)
        entry(image, 40 * sector, 28, "default.xex", 48, 100, isFolder = false)
        entry(image, 40 * sector + 28, 0, "zone", 49, sector, isFolder = true)
        entry(image, 49 * sector, 0, "common.ff", 50, 4 * sector - 10, isFolder = false)
        return image
    }

    private fun file(bytes: ByteArray): File = folder.newFile().also { it.writeBytes(bytes) }

    private fun check(bytes: ByteArray, disc: DiscCheck.Disc): DiscCheck.Result =
        RandomAccessFile(file(bytes), "r").channel.use { DiscCheck.check(it, "image.iso", disc) }

    // ---- the supported discs ---------------------------------------------------

    @Test
    fun everyTitleHasItsSupportedDisc() {
        // The images these apps were made with: their sizes, and where the game partition starts.
        val expected = mapOf(
            0x41560817L to (7_838_695_424L to DiscCheck.XGD2), // Modern Warfare 2
            0x415608CBL to (8_738_846_720L to DiscCheck.XGD3), // Modern Warfare 3
            0x415607E6L to (7_835_492_352L to DiscCheck.XGD2), // Call of Duty 4
            0x4156081CL to (7_835_492_352L to DiscCheck.XGD2), // World at War
            0x41560855L to (7_838_695_424L to DiscCheck.XGD2), // Black Ops
            0x41560914L to (8_738_846_720L to DiscCheck.XGD3), // Advanced Warfare
            0x4156091DL to (8_738_846_720L to DiscCheck.XGD3), // Black Ops III
        )
        val hashes = HashSet<String>()
        for ((title, value) in expected) {
            val disc = DiscCheck.disc(title)
            assertNotNull("no disc for %08X".format(title), disc)
            assertEquals(value.first, disc!!.size)
            assertEquals(value.second, disc.partition)
            assertTrue(disc.sha256.matches(Regex("[0-9a-f]{64}")))
            hashes += disc.sha256
        }
        val install = DiscCheck.disc(0x41560914L, install = true)!!
        assertEquals(8_738_846_720L, install.size)
        hashes += install.sha256
        assertEquals("each disc has its own SHA-256", expected.size + 1, hashes.size)
        assertNull(DiscCheck.disc(0x12345678L))
    }

    @Test
    fun modernWarfare3sImageIsTheSizeTheSupportTextNames() {
        val disc = DiscCheck.disc(0x415608CBL)!!
        assertEquals(8_738_846_720L, disc.size)
        assertEquals(8_704_768_000L, disc.partitionSize)
    }

    // ---- the layouts --------------------------------------------------------------

    @Test
    fun theWholeDiscAndItsGamePartitionAloneAreBothItsLayouts() {
        for (title in listOf(0x41560817L, 0x415608CBL, 0x415607E6L, 0x41560914L, 0x4156091DL)) {
            val disc = DiscCheck.disc(title)!!
            assertEquals(DiscCheck.Layout.WHOLE, DiscCheck.layoutOf(disc.size, disc.partition, disc))
            assertEquals(DiscCheck.Layout.PARTITION, DiscCheck.layoutOf(disc.partitionSize, 0, disc))
            // A sector short, a sector long, rebuilt smaller, or the whole size with the partition elsewhere.
            assertEquals(DiscCheck.Layout.OTHER, DiscCheck.layoutOf(disc.size - sector, disc.partition, disc))
            assertEquals(DiscCheck.Layout.OTHER, DiscCheck.layoutOf(disc.size + sector, disc.partition, disc))
            assertEquals(DiscCheck.Layout.OTHER, DiscCheck.layoutOf(disc.partitionSize - 1_000_000_000L, 0, disc))
            assertEquals(DiscCheck.Layout.OTHER, DiscCheck.layoutOf(disc.size, 0, disc))
            assertEquals(DiscCheck.Layout.OTHER, DiscCheck.layoutOf(disc.partitionSize, disc.partition, disc))
        }
    }

    // ---- where the files end ------------------------------------------------------

    @Test
    fun theFarthestFileIsFoundInsideAFolder() {
        val bytes = disc()
        // A disc whose whole image has a video partition before this one: the image is its game partition alone.
        val result = check(bytes, DiscCheck.Disc(DiscCheck.XGD2 + bytes.size, DiscCheck.XGD2, "0".repeat(64)))
        assertEquals(0L, result.base)
        assertEquals(50L * sector + 4 * sector - 10, result.farthest)
        assertEquals(0L, result.missing)
        assertEquals(DiscCheck.Layout.PARTITION, result.layout)
        assertTrue(result.matches)
    }

    @Test
    fun anImageCutShortIsToldByHowMuchIsMissing() {
        val whole = disc()
        val cut = whole.copyOf(51 * sector)
        val result = check(cut, DiscCheck.Disc(whole.size.toLong(), 0, "0".repeat(64)))
        assertEquals(3L * sector - 10, result.missing)
        assertEquals(DiscCheck.Layout.OTHER, result.layout)
        assertFalse(result.matches)
        assertTrue(result.toString(), "cut short by ${3L * sector - 10} bytes" in result.toString())
    }

    @Test
    fun anImageCutBeforeAFolderCountsTheFolder() {
        val whole = disc()
        // The folder's table is gone: what is in it cannot be known, the table's own end is.
        val result = check(whole.copyOf(49 * sector), DiscCheck.Disc(whole.size.toLong(), 0, "0".repeat(64)))
        assertEquals(50L * sector, result.farthest)
        assertEquals(sector.toLong(), result.missing)
        assertFalse(result.matches)
    }

    @Test
    fun anImageRebuiltLargerHoldsEveryFileButIsNotALayout() {
        val bytes = disc() + ByteArray(8 * sector)
        val result = check(bytes, DiscCheck.Disc(disc().size.toLong(), 0, "0".repeat(64)))
        assertEquals(0L, result.missing)
        assertEquals(DiscCheck.Layout.OTHER, result.layout)
        assertFalse(result.matches)
    }

    // ---- the SHA-256 ----------------------------------------------------------------

    @Test
    fun theSha256IsTheWholeFilesReadAsItGoes() {
        val bytes = ByteArray(3 * (1 shl 20) + 12345) { (it * 31).toByte() }
        val expected = MessageDigest.getInstance("SHA-256").digest(bytes).joinToString("") { "%02x".format(it) }
        var last = 0L to 0L
        val sha = RandomAccessFile(file(bytes), "r").channel.use { channel ->
            DiscCheck.sha256(channel, { done, total -> last = done to total }, { false })
        }
        assertEquals(expected, sha)
        assertEquals(bytes.size.toLong() to bytes.size.toLong(), last)
    }

    @Test
    fun theSha256StopsWhenAsked() {
        val bytes = ByteArray(3 * (1 shl 20))
        var reads = 0
        val sha = RandomAccessFile(file(bytes), "r").channel.use { channel ->
            DiscCheck.sha256(channel, { _, _ -> reads++ }, { reads >= 1 })
        }
        assertNull(sha)
        assertEquals(1, reads)
    }

    @Test
    fun theVerdictsAreKeptByImageAndSize() {
        val verdicts = mapOf(
            "/sdcard/Download/mw3.iso" to (8_738_846_720L to DiscHash.Verdict.SAME),
            "content://provider/document/42" to (8_738_846_720L to DiscHash.Verdict.DIFFERS),
        )
        assertEquals(verdicts, DiscHash.parse(DiscHash.format(verdicts)))
        // Lines that are not three fields, a size or a verdict are left out.
        assertEquals(emptyMap<String, Pair<Long, DiscHash.Verdict>>(), DiscHash.parse("\nimage\tbig\tSAME\nimage\t12\tMAYBE\nimage\t12"))
    }
}
