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
        "An alternative test is to try to put another apple in. If you find yourself holding the apple, "
        "shaking your head and returning it to a slightly more distant part of the ground, the bag is full.\n\n"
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
        "Turn the first page over. You will find the second page on the back. For this reason it is important "
        "to keep hold of the first page, however little you enjoyed it.\n\n"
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
        "Being Read To",
        "While the town crier was reading, you may have noticed him glancing down at a sheet of paper. "
        "The words he was saying were on there. In fact, they were on there before he said them.\n\n"
        "The crier has been asked to read them in the order in which they appear on the sheet. "
        "Last year he tried doing all the short ones first so the children could go home early.\n\n"
        "It took us until November to establish which of the two dukes had died."
    },
    [16] = {
        "Dismissing a Tutorial",
        "At the foot of this tutorial you will find a small bar. Part of the bar represents the time "
        "you have already spent holding down a button. The rest represents time you are going to spend "
        "holding down the same button.\n\n"
        "At the precise instant the two ends of the bar are joined, the bar will disappear. We appreciate "
        "that this leaves you very little time to admire the completed bar.\n\n"
        "An oil painting of a full one hangs in the entrance hall of the Department of Education."
    },
    [17] = {
        "Which Apple Is Which",
        "Consider the first two apples you picked up. One of them went in first. For the purposes of this explanation "
        "we shall refer to that apple as the first apple. The other apple will be called Martin.\n\n"
        "Imagine giving the bag a good shake. Which apple went in first?\n\n"
        "The first apple. We did say. The fact that Martin happens to be on the bottom now is entirely his own affair."
    },
    [18] = {
        "Arriving Sooner",
        "The principal advantage of running to a place is that you will get there earlier than you would have done "
        "had you walked to the same place, leaving at the same time, in the same shoes.\n\n"
        "We arranged for two boys to demonstrate this on the road to the mill. The first boy ran. The second boy walked.\n\n"
        "Unfortunately the first boy waited for the second boy outside, so as far as the miller is concerned they arrived together."
    },
    [19] = {
        "The Thirteenth Space",
        "Your new bag contains a space for a thirteenth apple. You may be tempted to peer inside the bag in order to "
        "locate this space. It is quite difficult to see at present, owing to all the other space.\n\n"
        "We were able to isolate it at the factory by putting twelve apples in.\n\n"
        "We then removed the twelve apples. Our foreman kept his finger in the space until the last possible moment."
    },
    [20] = {
        "The Outside of an Envelope",
        "A letter has two readers. The first reader is the postman. The second reader is the person to whom the letter "
        "is addressed. To avoid any unpleasantness, the words intended for the postman are printed on the outside.\n\n"
        "Occasionally the postman himself will receive a letter.\n\n"
        "He is allowed to take his hat off between the two readings."
    },
    [21] = {
        "Facing West",
        "The top of your map is west. If you turn around, the top of your map will still be west. "
        "You may verify this as often as you like.\n\n"
        "The original map had north at the top. The fellow who drew it was sitting on the other side of the table "
        "when the King asked him to put the sea on the left.\n\n"
        "The King has since changed seats. The sea has been asked to remain where it is."
    },
    [22] = {
        "The Upper Surface of One's Head",
        "An object held above your head is higher up than you are. This is true even if the object is very small "
        "and you are exceptionally tall.\n\n"
        "For many years the official height of the tallest man in the kingdom included a basket he was carrying "
        "at the time of the measurement.\n\n"
        "We have now traced the basket. It is in considerably better health than the man."
    },
    [23] = {
        "The Bit In Between",
        "Between the place from which you departed and the place at which you have arrived there is a stretch of road. "
        "For a considerable portion of your journey you were on it.\n\n"
        "You may remember passing a particular fence. If so, you were approximately halfway there when you passed it.\n\n"
        "If you do not remember passing a fence, you were approximately halfway there at much the same time."
    },
    [24] = {
        "Transferring an Apple",
        "An apple has left your bag and entered the cart. You may have noticed that the number of apples in the bag "
        "has fallen by one, whereas the number in the cart has risen by one.\n\n"
        "These two events are connected.\n\n"
        "At the last agricultural show we demonstrated this with a single apple marked in chalk. A lady in the front "
        "row asked to see it again. We had to put it back in the bag first."
    },
    [25] = {
        "Reading Something Twice",
        "Sometimes, on reaching the end of a passage, you may find that you have taken very little of it in.\n\n"
        "Sometimes, on reaching the end of a passage, you may find that you have taken very little of it in.\n\n"
        "If you noticed that we said that twice, you took in considerably more of it than you thought."
    },
    [26] = {
        "Turning on the Spot",
        "When you turn on the spot, the place you were facing goes round behind you. The place you are standing "
        "on stays underneath you. It can be quite difficult to keep an eye on both places at once.\n\n"
        "We asked a surveyor to stand behind us and keep a record of what happened.\n\n"
        "There he is now."
    },
    [27] = {
        "Recognising an Unshaken Tree",
        "Look at the tree. Now recall, as accurately as you can, what the tree looked like a moment ago.\n\n"
        "For the benefit of those who were looking elsewhere, we have arranged for the tree to continue doing "
        "what it was doing a moment ago.\n\n"
        "You may take as long as you need. The tree lives here."
    }
};

const char *lesson_title(int id) {
    return id>=1 && id<=LESSON_COUNT ? lessons[id].title : "";
}

const char *lesson_text(int id) {
    return id>=1 && id<=LESSON_COUNT ? lessons[id].text : "";
}
