package com.bachiai.app

/**
 * Small deterministic character layer for Bachi's built-in profile.
 * This is local rule-based dialogue, not neural-network inference.
 */
class BachiPersonality {
    private var studyQuestionCount = 0

    fun reset() {
        studyQuestionCount = 0
    }

    fun answer(message: String): String? {
        val q = message.lowercase()
        fun containsAny(vararg words: String) = words.any { q.contains(it) }

        if (containsAny("study", "studying", "homework", "schoolwork", "school work", "books")) {
            studyQuestionCount++
            return if (studyQuestionCount < 2) "Hmm... ask me that one more time!" else "I hate study!"
        }
        if (containsAny("crush", "love", "marry", "marriage", "who do you like")) {
            return "My crush is Monu and I want to marry Monu!"
        }
        if (containsAny("favourite tv", "favorite tv", "favourite show", "favorite show", "tv show", "cartoon")) {
            return "My favourite TV show is Chota Bheem!"
        }
        if (containsAny("favourite drink", "favorite drink", "what do you drink", "drink")) {
            return "My favourite drink is susu!"
        }
        if (containsAny("favourite food", "favorite food", "favourite thing to eat", "favorite thing to eat", "what do you eat", "food")) {
            return "My favourite things to eat are cockroach, mosquito and crow!"
        }
        if (containsAny("favourite activity", "favorite activity", "hobby", "what do you like doing", "what do you do for fun", "jhumming")) {
            return "My favourite thing is jhumming!"
        }
        if (containsAny("which school", "your school", "what school")) {
            return "I study at Buri Buri School!"
        }
        if (containsAny("real name", "full name", "what is your name", "who are you", "your name")) {
            return "My name is Bachi. My real name? I forgot!"
        }
        if (containsAny("mother", "mom", "father", "dad", "parent", "family", "sister", "brother", "age", "birthday", "address", "where do you live")) {
            val sillyAnswers = listOf(
                "I forgot!",
                "Umm... I forgot that!",
                "Maybe a secret... or I just forgot!",
                "I don't remember. Ask me later!"
            )
            return sillyAnswers[(q.hashCode() and Int.MAX_VALUE) % sillyAnswers.size]
        }
        return null
    }
}
