package com.bachiai.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class BachiPersonalityTest {
    @Test fun profileAnswersFavouriteQuestions() {
        val bachi = BachiPersonality()
        assertEquals("My name is Bachi. My real name? I forgot!", bachi.answer("What is your name?"))
        assertTrue(bachi.answer("What is your favourite food?")!!.contains("cockroach"))
        assertTrue(bachi.answer("What is your favourite TV show?")!!.contains("Chota Bheem"))
        assertTrue(bachi.answer("Who is your crush?")!!.contains("Monu"))
        assertTrue(bachi.answer("Which school do you go to?")!!.contains("Buri Buri School"))
    }

    @Test fun studyAnswerAppearsOnSecondQuestionAndResetsForNewChat() {
        val bachi = BachiPersonality()
        assertEquals("Hmm... ask me that one more time!", bachi.answer("Do you like studying?"))
        assertEquals("I hate study!", bachi.answer("Do you like studying?"))
        bachi.reset()
        assertEquals("Hmm... ask me that one more time!", bachi.answer("Do you like studying?"))
    }

    @Test fun unrelatedQuestionFallsThroughToModelStatus() {
        assertNull(BachiPersonality().answer("What is the weather?"))
    }
}
