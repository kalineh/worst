#include "game.h"

static const struct {
    const char *title, *text;
} lessons[] = {
    [1] = {
        "Understanding the Apple Counter",
        "You have acquired an apple. Please take this opportunity to acquaint yourself with the Apple Counter, "
        "an on-screen numerical representation of the number of apples presently in your possession.\n\n"
        "Upon the successful acquisition of one (1) apple, the number displayed by the Apple Counter will "
        "increase by one (1). For instance, if you possess zero (0) apples and obtain one (1) apple, you will "
        "observe that the Apple Counter, which previously read zero (0), now reads one (1).\n\n"
        "This principle also applies to subsequent apples. An apple which you can see but have yet to acquire "
        "is, for counting purposes, somebody else's apple. Looking at an apple twice does not constitute "
        "acquiring it twice.\n\n"
        "To determine how many apples you have, consult the Apple Counter."
    },
    [2] = {
        "Walking Backwards",
        "In the course of a journey you may wish to leave a place while continuing to look at it. "
        "This is particularly useful if you have just said goodbye to the King and he appears to be "
        "drawing breath to say something else.\n\n"
        "Take a step backwards. Observe that the King is now slightly smaller. Further steps will "
        "produce further reductions in the apparent size of the King.\n\n"
        "For the avoidance of doubt, His Majesty remains six feet tall."
    },
    [3] = {
        "Being on the Ground Again",
        "A jump begins when your feet leave the ground. It ends when the ground comes back into "
        "contact with your feet. The part in between is generally regarded as the jump.\n\n"
        "You may land on a different piece of ground from the one you used to take off. This is "
        "perfectly acceptable. Both pieces belong to the Crown.\n\n"
        "If you land on the very same spot, please be assured that you did go somewhere. You went up."
    },
    [4] = {
        "Locating an Apple After Lunch",
        "You have eaten an apple. Please take a moment to look in your bag for the apple you have eaten. "
        "You will find that it has gone.\n\n"
        "If you do find an apple, it is essential that you understand that this is a different apple. "
        "You can establish this beyond reasonable doubt by eating it.\n\n"
        "We have been asked to point out that the second part of this exercise is optional. "
        "The village school got through most of September's harvest."
    },
    [5] = {
        "An Offering of One Apple",
        "Consider an altar to which you have brought one (1) apple. Upon making your offering, "
        "you will be credited with one (1) apple towards the salvation of the kingdom.\n\n"
        "The distance you carried the apple has no bearing on this figure. Neither does the steepness "
        "of the hill, the state of the road or the number of times you had to stop and pick it up again.\n\n"
        "We did read your letter. It sounds like a very big hill."
    },
    [6] = {
        "How to Tell When a Bag Is Full",
        "Your bag is full when the number of apples in it is equal to the number of apples that will fit in it. "
        "These two numbers are displayed side by side for your convenience.\n\n"
        "An alternative test is to try to put another apple in. If the apple stays where it is and you "
        "find yourself standing over it pressing the same button with increasing firmness, the bag is full.\n\n"
        "We tried putting a little bell in there. It took up the space of one apple."
    },
    [7] = {
        "Identifying the Cart Handles",
        "At one end of your cart you will find two lengths of wood sticking out. These are the handles. "
        "There is one for each hand, arranged in the same order as your hands.\n\n"
        "Greg recommends taking a handle in each hand and walking away from the cart. If you have "
        "performed this operation correctly, you will find it surprisingly difficult to get any further away from it.\n\n"
        "To leave the cart behind, let go of it."
    },
    [8] = {
        "What a Closed Bridge Means",
        "The word CLOSED on a bridge indicates that persons wishing to cross the river by means of "
        "that bridge will have to wait until it opens. You may still look across the river free of charge. "
        "Waving is permitted in both directions.\n\n"
        "For the benefit of travellers approaching from the other direction, a second CLOSED sign has "
        "been erected at the far end.\n\n"
        "The man who put it there is staying with his sister until we can get him back."
    },
    [9] = {
        "The Wet Part of Water",
        "The wet part of the river begins at the edge nearest you and extends all the way across to "
        "the edge on the other side. It also goes down quite a long way.\n\n"
        "You have been returned to a piece of dry land with which you are already familiar. "
        "Please take this opportunity to compare the two surfaces.\n\n"
        "Ideally we would have given you this information a little earlier. It is very difficult "
        "to tell who is just going over for a look."
    },
    [10] = {
        "How to Turn a Page",
        "You have closed your journal. While the contents are still fresh in your mind, let us "
        "consider how you might have read some of the other pages.\n\n"
        "With the journal open, press Right to see the next page. Press Left to return to the page "
        "you were on. You have now turned two pages and are in an excellent position to read the first one again.\n\n"
        "This lesson was originally printed on the second page. Nobody seemed to be getting to it."
    },
    [11] = {
        "Recognising a Recently Shaken Tree",
        "During a successful shaking, the tree will move a short distance to one side, reconsider, "
        "and move a short distance to the other side. This may happen several times.\n\n"
        "Once the tree has come to rest it will look almost exactly as it did before you shook it. "
        "In many cases even the number of apples on the tree will be the same.\n\n"
        "Should you require independent confirmation that the tree moved, please arrange for a friend "
        "to be present beforehand."
    },
    [12] = {
        "Waiting for Greg",
        "When accompanying Greg, you may occasionally arrive at the next part of the road some time "
        "before Greg does. The interval between these two arrivals is known locally as waiting for Greg.\n\n"
        "You can pass the time by asking Greg what time it is. We tried this on Tuesday at a quarter past ten. "
        "It is now Friday.\n\n"
        "He has just got to the bit where his father took him into town to see a clock for the first time."
    },
    [13] = {
        "The Far Side of the River",
        "You have reached the far side of the river. You may be surprised to learn that the far side "
        "of the river is now the side you have just come from. Please resist the natural urge to go back.\n\n"
        "If you are meeting somebody who has agreed to wait for you on the far side, it is important "
        "to establish where they were standing when they said this.\n\n"
        "The Department of Crossings wishes to apologise to both wedding parties."
    },
    [14] = {
        "Standing Still",
        "To stand still, bring yourself to a halt and continue to be in the place where you stopped. "
        "It is quite safe to look around. Your head is allowed to go round a bit. You may also blink.\n\n"
        "For practice, select a spot on the ground and remain there for the time it takes to read "
        "this paragraph. You should finish the exercise on or very near the spot you selected.\n\n"
        "We have paused the game to give you a sporting chance."
    },
    [15] = {
        "Reading a Royal Decree",
        "Begin with the word in the top left corner of the notice. Read each successive word until "
        "you run out of notice on the right. At this point it is customary to go back to the left "
        "and down a little. Continue until you reach the bottom right corner.\n\n"
        "Please read all the way to the bottom. Important information is sometimes added after the "
        "King has signed his name and gone to bed.\n\n"
        "In the present case it was the last two zeroes."
    },
    [16] = {
        "Dismissing a Tutorial",
        "To dismiss a tutorial, press and hold the indicated key. Continue to hold it while the "
        "little bar fills up. Releasing the key partway through tells us you would like to have "
        "another go at filling the little bar.\n\n"
        "Once the bar is full you will be asked whether you wish to read this information again. "
        "Please select No. We have taken the liberty of selecting Yes for you.\n\n"
        "If you have just read this sentence for the second time, welcome back."
    }
};

const char *lesson_title(int id) {
    return id>=1 && id<=16 ? lessons[id].title : "";
}

const char *lesson_text(int id) {
    return id>=1 && id<=16 ? lessons[id].text : "";
}
