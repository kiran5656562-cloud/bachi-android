package com.bachiai.app
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.LinearLayout
import android.widget.TextView
import androidx.constraintlayout.widget.ConstraintLayout
import androidx.core.content.ContextCompat
import androidx.recyclerview.widget.RecyclerView
class ChatAdapter : RecyclerView.Adapter<ChatAdapter.MessageViewHolder>() {
    private val items = mutableListOf<ChatMessage>()
    fun replaceAll(messages: List<ChatMessage>) {
        items.clear()
        items.addAll(messages)
        notifyDataSetChanged()
    }
    fun addMessage(message: ChatMessage) {
        items.add(message)
        notifyItemInserted(items.lastIndex)
    }
    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): MessageViewHolder {
        val view = LayoutInflater.from(parent.context).inflate(R.layout.item_chat_message, parent, false)
        return MessageViewHolder(view)
    }
    override fun onBindViewHolder(holder: MessageViewHolder, position: Int) { holder.bind(items[position]) }
    override fun getItemCount(): Int = items.size
    class MessageViewHolder(itemView: View) : RecyclerView.ViewHolder(itemView) {
        private val bubble: LinearLayout = itemView.findViewById(R.id.bubbleContainer)
        private val senderLabel: TextView = itemView.findViewById(R.id.textSenderLabel)
        private val messageBody: TextView = itemView.findViewById(R.id.textMessageBody)
        fun bind(message: ChatMessage) {
            val ctx = itemView.context
            val params = bubble.layoutParams as ConstraintLayout.LayoutParams
            if (message.sender == MessageSender.USER) {
                params.horizontalBias = 1.0f
                bubble.setBackgroundResource(R.drawable.bg_bubble_user)
                val color = ContextCompat.getColor(ctx, R.color.bachi_on_bubble_user)
                senderLabel.setTextColor(color)
                messageBody.setTextColor(color)
            } else {
                params.horizontalBias = 0.0f
                bubble.setBackgroundResource(R.drawable.bg_bubble_system)
                senderLabel.setTextColor(ContextCompat.getColor(ctx, R.color.bachi_primary))
                messageBody.setTextColor(ContextCompat.getColor(ctx, R.color.bachi_on_bubble_system))
            }
            bubble.layoutParams = params
            senderLabel.text = message.title
            messageBody.text = message.body
        }
    }
}
