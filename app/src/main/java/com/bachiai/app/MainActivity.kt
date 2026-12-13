package com.bachiai.app
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.view.inputmethod.EditorInfo
import android.widget.EditText
import android.widget.ImageButton
import android.widget.Toast
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.ViewCompat
import androidx.core.view.WindowInsetsCompat
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.google.android.material.appbar.MaterialToolbar
import java.io.File
import java.io.FileOutputStream
import java.util.concurrent.Executors
import kotlin.math.max
class MainActivity : AppCompatActivity() {
    private lateinit var recyclerMessages: RecyclerView
    private lateinit var editMessage: EditText
    private lateinit var buttonSend: ImageButton
    private lateinit var adapter: ChatAdapter
    private val nativeBridge = BachiNativeBridge()
    private val bachiPersonality = BachiPersonality()
    private val inferenceExecutor = Executors.newSingleThreadExecutor()
    private var nextMessageId = 1L
    private var rnnHandle = 0L
    private var transformerHandle = 0L
    private var pendingTokenizerFile: File? = null
    private val modelPicker = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            val tokenizer = pendingTokenizerFile
            val modelFile = copySelectedFile(uri, "bachi-100m.bachi")
            if (tokenizer == null || modelFile == null) {
                showToast("Could not copy the selected model file.")
            } else {
                val loaded = nativeBridge.loadTransformer(tokenizer.absolutePath, modelFile.absolutePath)
                if (loaded == 0L) {
                    showToast("Model load failed. Check that the .bpe and .bachi files match.")
                } else {
                    if (transformerHandle != 0L) nativeBridge.destroyTransformer(transformerHandle)
                    transformerHandle = loaded
                    showToast("Bachi 100 MB Transformer loaded. It runs offline.")
                }
            }
        }
    }
    private val tokenizerPicker = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            pendingTokenizerFile = copySelectedFile(uri, "bachi-tokenizer.bpe")
            if (pendingTokenizerFile == null) showToast("Could not copy the tokenizer file.")
            else modelPicker.launch(arrayOf("*/*"))
        }
    }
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
                R.id.action_load_model -> { tokenizerPicker.launch(arrayOf("*/*")); true }
                else -> false
            }
        }
        buttonSend.setOnClickListener { handleSendMessage() }
        editMessage.setOnEditorActionListener { _, actionId, _ ->
            if (actionId == EditorInfo.IME_ACTION_SEND) { handleSendMessage(); true } else false
        }
        startNewChat()
        loadBundledModel()
    }
    private fun loadBundledModel() {
        inferenceExecutor.execute {
            val result = runCatching {
                val dir = File(filesDir, "model").apply { mkdirs() }
                val tokenizer = File(dir, "bachi-tokenizer.bpe")
                val model = File(dir, "bachi-100m.bachi")
                assets.open("bachi-tokenizer.bpe").use { input -> tokenizer.outputStream().use { input.copyTo(it) } }
                assets.open("bachi-100m.bachi").use { input -> model.outputStream().use { input.copyTo(it) } }
                nativeBridge.loadTransformer(tokenizer.absolutePath, model.absolutePath)
            }.getOrDefault(0L)
            runOnUiThread {
                if (!isFinishing && !isDestroyed) {
                    if (result != 0L) {
                        if (transformerHandle != 0L) nativeBridge.destroyTransformer(transformerHandle)
                        transformerHandle = result
                        showToast("Bachi's 100 MB offline Transformer is ready.")
                    } else {
                        showToast("The 100 MB Transformer could not load. Import its matching .bpe and .bachi files.")
                    }
                } else if (result != 0L) nativeBridge.destroyTransformer(result)
            }
        }
    }
    private fun copySelectedFile(uri: Uri, name: String): File? {
        return try {
            val targetDir = File(filesDir, "model").apply { mkdirs() }
            val target = File(targetDir, name)
            val input = contentResolver.openInputStream(uri) ?: return null
            input.use { source ->
                FileOutputStream(target).use { output ->
                    val buffer = ByteArray(8192)
                    var total = 0L
                    while (true) {
                        val count = source.read(buffer)
                        if (count < 0) break
                        total += count
                        if (total > 256L * 1024L * 1024L) return null
                        output.write(buffer, 0, count)
                    }
                }
            }
            target
        } catch (_: Exception) { null }
    }
    private fun showToast(message: String) { Toast.makeText(this, message, Toast.LENGTH_LONG).show() }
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
        val activeTransformer = transformerHandle
        if (activeTransformer != 0L) {
            buttonSend.isEnabled = false
            inferenceExecutor.execute {
                val answer = runCatching { nativeBridge.generateTransformer(activeTransformer, text, 48) }.getOrNull()
                runOnUiThread {
                    if (!isFinishing && !isDestroyed) {
                        val body = answer?.takeIf { it.isNotBlank() } ?: "I could not generate a response. Please try again."
                        adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, "Bachi", body))
                        recyclerMessages.smoothScrollToPosition(adapter.itemCount - 1)
                        buttonSend.isEnabled = true
                    }
                }
            }
            return
        }
        val activeModel = rnnHandle
        if (activeModel != 0L) {
            buttonSend.isEnabled = false
            inferenceExecutor.execute {
                val answer = runCatching { nativeBridge.generateRnn(activeModel, text, 48) }.getOrNull()
                runOnUiThread {
                    if (!isFinishing && !isDestroyed) {
                        val body = answer?.takeIf { it.isNotBlank() }
                            ?: fallbackReply(text)
                        adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, "Bachi", body))
                        recyclerMessages.smoothScrollToPosition(adapter.itemCount - 1)
                        buttonSend.isEnabled = true
                    }
                }
            }
            return
        }
        // Always send a reply, even before a trained model has been loaded.
        adapter.addMessage(ChatMessage(nextMessageId++, MessageSender.SYSTEM_STATUS, "Bachi", fallbackReply(text)))
        recyclerMessages.smoothScrollToPosition(adapter.itemCount - 1)
    }
    private fun fallbackReply(message: String): String {
        val cleaned = message.trim().replace(Regex("\\s+"), " ")
        val excerpt = if (cleaned.length > 180) cleaned.take(177) + "..." else cleaned
        val lower = cleaned.lowercase()
        return when {
            lower in listOf("hi", "hello", "hey", "hii", "hiii") ->
                "Hey! I'm Bachi. I'm here. What shall we talk about?"
            lower.contains("thank") ->
                "You're welcome! Ask me anything. I'm still learning, but I'll try."
            lower.endsWith("?") ->
                "I got your question: \"$excerpt\". My custom brain is still learning, so I may not know the answer yet. Try asking in a simpler way."
            else ->
                "I heard you: \"$excerpt\". I'm still learning. Tell me a little more and I'll try to respond."
        }
    }
    override fun onDestroy() {
        inferenceExecutor.shutdownNow()
        if (rnnHandle != 0L) nativeBridge.destroyRnnModel(rnnHandle)
        if (transformerHandle != 0L) nativeBridge.destroyTransformer(transformerHandle)
        rnnHandle = 0L
        transformerHandle = 0L
        super.onDestroy()
    }
}
