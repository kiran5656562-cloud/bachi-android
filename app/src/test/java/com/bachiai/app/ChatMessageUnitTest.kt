package com.bachiai.app
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
class ChatMessageUnitTest {
    @Test fun messageStoresSenderAndBody() {
        val msg = ChatMessage(1L, MessageSender.USER, "You", "Hello Bachi")
        assertEquals(1L, msg.id)
        assertEquals(MessageSender.USER, msg.sender)
        assertEquals("Hello Bachi", msg.body)
    }
    @Test fun runtimeInfoFieldsMatchExpectedDefaults() {
        val info = RuntimeInfo(1, 16384, 8, true, true, true, "0.1.0-m1")
        assertTrue(info.isArm64)
        assertEquals(16384, info.pageSizeBytes)
    }
}
