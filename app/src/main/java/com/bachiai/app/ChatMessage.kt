package com.bachiai.app
enum class MessageSender { USER, SYSTEM_STATUS }
data class ChatMessage(
    val id: Long,
    val sender: MessageSender,
    val title: String,
    val body: String
)
