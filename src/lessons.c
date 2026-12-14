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
        "In the course of a journey you may wish to leave a place while continuing to look at it. To do this, "
        "face the place you wish to leave and take a step backwards.\n\n"
        "After one step you will be a step further away. Provided you have kept facing the place, you should be "
        "able to see the piece of ground on which you were standing before you took the step.\n\n"
        "With each subsequent step, a further step's worth of ground will become visible between you and the "
        "first piece of ground."
    },
    [3] = {
        "Being on the Ground Again",
        "A jump begins when your feet leave the ground. It ends when the ground comes back into "
        "contact with your feet. The part in between is generally regarded as the jump.\n\n"
        "On landing, check whether your feet are still in contact with the ground. It is quite usual for this "
        "contact to continue for some time after the jump has ended.\n\n"
        "Only the initial contact forms part of the landing. The remainder of the time spent on the ground is "
        "time spent on the ground following the landing."
    },
    [4] = {
        "Locating an Apple After Lunch",
        "You have eaten an apple. Please take a moment to look in your bag for the apple you have eaten. "
        "You will find that it has gone.\n\n"
        "If you do find an apple, it is important to establish how many apples were in the bag immediately before "
        "you ate the apple. For example, if there were two, the presence of one apple is entirely consistent with "
        "the absence of the other.\n\n"
        "In this example the apple you can see is the one you have yet to eat."
    },
    [5] = {
        "An Offering of One Apple",
        "Consider an altar to which you have brought one (1) apple. Upon making your offering, "
        "you will be credited with one (1) apple towards the salvation of the kingdom.\n\n"
        "The distance you carried the apple has no bearing on this figure. Neither does the steepness "
        "of the hill, the state of the road or the number of times you had to stop and pick it up again.\n\n"
        "In the event that you picked up the same apple on three separate occasions, enter one (1) apple in your "
        "calculation. The figure three (3) refers to the number of occasions."
    },
    [6] = {
        "How to Tell When a Bag Is Full",
        "Your bag is full when the number of apples in it is equal to the number of apples that will fit in it. "
        "These two numbers are displayed side by side for your convenience.\n\n"
        "An alternative test is to try to put another apple in. If you find yourself holding the apple, "
        "shaking your head and returning it to a slightly more distant part of the ground, the bag is full.\n\n"
        "The apple used to carry out this test should be excluded from the number of apples in the bag, including "
        "for the brief period during which you were holding it."
    },
    [7] = {
        "Identifying the Cart Handles",
        "At one end of your cart you will find two lengths of wood sticking out. These are the handles. "
        "There is one for each hand, arranged in the same order as your hands.\n\n"
        "Take a handle in each hand and begin walking away from the cart. As the handles are attached to the "
        "cart, moving the handles a short distance will move the cart a corresponding distance.\n\n"
        "To determine how far you have pulled the cart, measure from the place where the cart was to the place "
        "where the cart is. The distance from yourself to the cart should have changed very little."
    },
    [8] = {
        "What a Closed Bridge Means",
        "The word CLOSED on a bridge indicates that persons wishing to cross the river by means of that bridge "
        "will have to wait until it opens.\n\n"
        "A second CLOSED sign has been provided at the other end for the benefit of persons wishing to cross in "
        "the opposite direction. Both signs refer to the entire length of the bridge.\n\n"
        "It is sufficient to read the sign at your end. The information on the other sign applies equally to you."
    },
    [9] = {
        "The Wet Part of Water",
        "The wet part of the river begins at the edge nearest you and extends all the way across to "
        "the edge on the other side. It also goes down quite a long way.\n\n"
        "You have been returned to a piece of dry land with which you are already familiar. "
        "Please take this opportunity to compare the two surfaces.\n\n"
        "Pay particular attention to the extent to which each surface supports your weight. On dry land the soles "
        "of your feet will ordinarily be level with the surface. In the case of water it is quite common for the "
        "surface to be some distance above your feet."
    },
    [10] = {
        "How to Turn a Page",
        "Locate the page you are currently reading. If the page you wish to read is the following page, it will "
        "be necessary to turn the page you are currently reading.\n\n"
        "Turn one page. The page previously referred to as the following page is now the page you are currently "
        "reading.\n\n"
        "Before turning the page you are currently reading, establish whether it is the page you wished to read "
        "when you turned the previous page."
    },
    [11] = {
        "Recognising a Recently Shaken Tree",
        "During a successful shaking, the tree will move a short distance to one side and then a short distance "
        "to the other side. This may happen several times.\n\n"
        "Once the tree has come to rest it will look almost exactly as it did before you shook it. In many cases "
        "even the number of apples on the tree will be the same.\n\n"
        "For this reason, the most suitable time to observe the movement of the tree is during the shaking "
        "itself."
    },
    [12] = {
        "Waiting for Greg",
        "When accompanying Greg, you may occasionally arrive at the next part of the road some time "
        "before Greg does. The interval between these two arrivals is known locally as waiting for Greg.\n\n"
        "For example, suppose you have reached a particular point on the road and Greg is still approaching that "
        "point. You have been waiting for Greg since you reached the point, including any time you spent looking "
        "back to see whether you would have to wait for Greg.\n\n"
        "Once Greg reaches you, any further time you spend there will also be time spent by Greg."
    },
    [13] = {
        "The Far Side of the River",
        "You have reached the far side of the river. The far side of the river is now the side you have just come "
        "from.\n\n"
        "To establish which side is the far side at any given time, first establish which side you are on. The "
        "bank immediately beneath your feet is the near bank. The other bank is the far bank.\n\n"
        "Should you wish to indicate the far bank to a person standing on it, point to the ground at that "
        "person's feet. From their position this will be the near bank."
    },
    [14] = {
        "Standing Still",
        "To stand still, bring yourself to a halt and continue to be in the place where you stopped. Take note of "
        "the position of your feet relative to a nearby feature of the ground.\n\n"
        "For practice, remain there for the time it takes to read this paragraph. On completing the paragraph, "
        "compare the present position of your feet with the position you took note of earlier.\n\n"
        "If the positions are identical, it remains to establish whether you went anywhere in the meantime."
    },
    [15] = {
        "Being Read To",
        "While the town crier was reading, you may have noticed him glancing down at a sheet of paper. "
        "The words he was saying were on there. In fact, they were on there before he said them.\n\n"
        "As each word is read aloud, it remains on the sheet. A word near the beginning of a sentence may "
        "therefore still be visible even after the crier has reached the end of that sentence.\n\n"
        "To follow the reading on the sheet, move your attention from the word the crier has just finished saying "
        "to the word immediately following it."
    },
    [16] = {
        "Dismissing a Tutorial",
        "At the foot of this tutorial you will find a small bar. Part of the bar represents the time "
        "you have already spent holding down a button. The rest represents time you are going to spend "
        "holding down the same button.\n\n"
        "If you release the button before the bar is full, the time you have already spent holding the button "
        "will cease to count towards the time for which the button must be held.\n\n"
        "For example, two consecutive holds of four seconds each will occupy eight seconds of your time. The "
        "longest period for which you held the button on either occasion was four seconds."
    },
    [17] = {
        "Which Apple Is Which",
        "Consider the first two apples you picked up. For the purposes of this explanation, the apple you picked "
        "up first will be referred to as the first apple. The other apple is the second apple.\n\n"
        "Suppose you now remove the second apple from the bag, followed by the first apple. The first apple to "
        "come out of the bag will be the second apple.\n\n"
        "It is therefore necessary, when referring to the first apple, to specify whether you are putting the "
        "apples in or taking them out."
    },
    [18] = {
        "Arriving Sooner",
        "The principal advantage of running to a place is that you will get there earlier than you would have done "
        "had you walked to the same place, leaving at the same time, in the same shoes.\n\n"
        "Suppose the walk takes ten minutes and the run takes six. On arriving after six minutes, you will have "
        "four minutes left of the time it would have taken you to walk.\n\n"
        "These four minutes begin when you arrive. They do not begin when you set off, as you will still be on "
        "your way for the first six minutes."
    },
    [19] = {
        "The Thirteenth Space",
        "Your new bag contains a space for a thirteenth apple. You may be tempted to peer inside the bag in order to "
        "locate this space. It is quite difficult to see at present, owing to all the other space.\n\n"
        "To locate the additional space, place twelve apples in the bag. The space now available for an apple is "
        "the additional space.\n\n"
        "If you have already put a thirteenth apple in the bag, the space in question is the space currently "
        "occupied by that apple. Remove one apple in order to examine the space."
    },
    [20] = {
        "The Outside of an Envelope",
        "The name on the outside of an envelope indicates the person to whom the letter inside the envelope is "
        "addressed. This allows the person delivering the letter to determine who is to receive it while the "
        "envelope is still closed.\n\n"
        "Where a letter is addressed to the person who wrote it, the same name may appear twice on the outside of "
        "the envelope.\n\n"
        "Only one delivery is required. The two names relate to the same letter."
    },
    [21] = {
        "Facing West",
        "The top of your map is west. If you turn around, the top of your map will still be west. "
        "You may verify this as often as you like.\n\n"
        "To face in the direction indicated by the top of your map, turn until you are facing west. If you are "
        "facing east, the direction indicated by the top of the map is directly behind you.\n\n"
        "During the turn you may find it helpful to keep track of which edge of the map is the top edge. This is "
        "the edge which was at the top when you began to turn."
    },
    [22] = {
        "The Upper Surface of One's Head",
        "An object held above your head is higher up than you are. This is true even if the object is very small "
        "and you are exceptionally tall.\n\n"
        "To determine the distance between the apple and the top of your head, measure from the ground to the "
        "underside of the apple. From this measurement deduct the distance from the ground to the top of your "
        "head.\n\n"
        "Both measurements should be taken while you are standing on the same piece of ground. Leave the apple "
        "where it is for the duration of the second measurement."
    },
    [23] = {
        "The Bit In Between",
        "Between the place from which you departed and the place at which you have arrived there is a stretch of road. "
        "For a considerable portion of your journey you were on it.\n\n"
        "At the halfway point you had travelled half the distance you have now travelled. At the time, the "
        "remaining half of the journey was still ahead of you.\n\n"
        "That half of the journey is now behind you. It is the more recent of the two halves and the one you "
        "would travel along first if you were to return by the same route."
    },
    [24] = {
        "Transferring an Apple",
        "An apple has left your bag and entered the cart. You may have noticed that the number of apples in the bag "
        "has fallen by one, whereas the number in the cart has risen by one.\n\n"
        "To determine the number of apples transferred, you may count either the apples that left the bag or the "
        "apples that entered the cart.\n\n"
        "Counting both will give a total of two (2). In this instance you will have counted the apple once on the "
        "way out of the bag and again on the way into the cart."
    },
    [25] = {
        "Reading Something Twice",
        "Sometimes, on reaching the end of a passage, you may find that you have taken very little of it in.\n\n"
        "Sometimes, on reaching the end of a passage, you may find that you have taken very little of it in.\n\n"
        "The second occurrence of the preceding sentence has been provided to allow you to read the sentence a "
        "second time without having to return to the beginning of the first occurrence."
    },
    [26] = {
        "Turning on the Spot",
        "When you turn on the spot, the place you were facing goes round behind you. The place you are standing "
        "on stays underneath you. It can be quite difficult to keep an eye on both places at once.\n\n"
        "To turn all the way round, continue turning until you are facing the way you were facing before you "
        "began to turn. At this point you may stop turning.\n\n"
        "If you were already facing this way when you began, you will still need to turn all the way round in "
        "order to have turned all the way round."
    },
    [27] = {
        "Recognising an Unshaken Tree",
        "Look at the tree. Now recall, as accurately as you can, what the tree looked like a moment ago.\n\n"
        "If you were looking elsewhere at the time, continue looking at the tree for a moment. You may now use "
        "the beginning of this moment as the earlier point in time for the purposes of the comparison.\n\n"
        "Pay particular attention to the position of the trunk. In the absence of shaking, the trunk will have "
        "occupied its present position throughout the period of observation."
    }
};

const char *lesson_title(int id) {
    return id>=1 && id<=LESSON_COUNT ? lessons[id].title : "";
}

const char *lesson_text(int id) {
    return id>=1 && id<=LESSON_COUNT ? lessons[id].text : "";
}
