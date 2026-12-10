package com.bachiai.app
import android.content.Intent
import android.os.Bundle
import android.view.inputmethod.EditorInfo
import android.widget.EditText
import android.widget.ImageButton
import androidx.activity.enableEdgeToEdge
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.google.android.material.appbar.MaterialToolbar
import kotlin.math.max
class MainActivity : AppCompatActivity() {
    private lateinit var recyclerMessages: RecyclerView
    private lateinit var editMessage: EditText
    private lateinit var buttonSend: ImageButton
    private lateinit var adapter: ChatAdapter
    private val nativeBridge = BachiNativeBridge()
    private val bachiPersonality = BachiPersonality()
    private var nextMessageId = 1L
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContentView(R.layout.activity_main)
        val root = findViewById<android.view.View>(R.id.rootChatLayout)
        val toolbar = findViewById<MaterialToolbar>(R.id.topAppBar)
        recyclerMessages = findViewById(R.id.recyclerMessages)
        editMessage = findViewById(R.id.editMessage)
        buttonSend = findViewById(R.id.buttonSend)
        ViewCompat.setOnApplyWindowInsetsListener(root) { view, windowInsets ->
            val sysBars = windowInsets.getInsets(WindowInsetsCompat.Type.systemBars())
            val ime = windowInsets.getInsets(WindowInsetsCompat.Type.ime())
            view.setPadding(sysBars.left, sysBars.top, sysBars.right, max(sysBars.bottom, ime.bottom))
            windowInsets
        }
        adapter = ChatAdapter()
        recyclerMessages.layoutManager = LinearLayoutManager(this).apply { stackFromEnd = true }
        recyclerMessages.adapter = adapter
        toolbar.setOnMenuItemClickListener { item ->
            when (item.itemId) {
                R.id.action_new_chat -> { startNewChat(); true }
                R.id.action_settings -> { startActivity(Intent(this, SettingsActivity::class.java)); true }
                else -> false
            }
        }
        buttonSend.setOnClickListener { handleSendMessage() }
        editMessage.setOnEditorActionListener { _, actionId, _ ->
            if (actionId == EditorInfo.IME_ACTION_SEND) { handleSendMessage(); true } else false
        }
        startNewChat()
    }
    private fun startNewChat() {
        val welcome = ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, "Bachi AI", getString(R.string.welcome_banner))
        bachiPersonality.reset()
        adapter.replaceAll(listOf(welcome))
        recyclerMessages.scrollToPosition(0)
    }
    private fun handleSendMessage() {
        val text = editMessage.text?.toString()?.trim().orEmpty()
        if (text.isEmpty()) return
        editMessage.text?.clear()
        adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.USER, "You", text))
        val characterReply = bachiPersonality.answer(text)
        if (characterReply != null) {
            adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, "Bachi", characterReply))
            recyclerMessages.smoothScrollToPosition(adapter.itemCount - 1)
            return
        }
        val probe = nativeBridge.runDiagnosticProbe()
        val noticeBody = getString(R.string.m2_unconnected_reply_body, probe.pingResult)
        adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, getString(R.string.m2_unconnected_reply_header), noticeBody))
        recyclerMessages.smoothScrollToPosition(adapter.itemCount - 1)
    }
}
