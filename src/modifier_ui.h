// modifier_ui.h — Modifiers panel stack UI and reorder handling.
// Extracted from main.cpp.
#pragma once

void modifier_ui()
{
	Modifier *walker = gModifierRoot;
	Modifier *prev = 0;

	while (walker)
	{
		int ret = walker->ui();
		if (ret == 1) // move down: swap curr with next
		{
			if (walker->mNext)
			{
				Modifier *curr = walker;
				Modifier *next = walker->mNext;
				Modifier *after = next->mNext;
				// prev -> curr -> next -> after   =>   prev -> next -> curr -> after
				curr->mNext = after;
				next->mNext = curr;
				if (prev == 0)
					gModifierRoot = next;
				else
					prev->mNext = next;
				// next is drawn at its new position next frame; curr was just drawn.
				prev = curr;
				walker = after;
			}
			else
			{
				prev = walker;
				walker = walker->mNext;
			}
		}
		else if (ret == 2) // move up: swap prev with curr
		{
			if (prev != 0)
			{
				Modifier *curr = walker;
				Modifier *prevNode = prev;
				Modifier *prevPrev = 0;
				// find node before prev
				Modifier *w = gModifierRoot;
				while (w && w->mNext != prevNode)
					w = w->mNext;
				prevPrev = w;
				Modifier *after = curr->mNext;
				// prevPrev -> prev -> curr -> after   =>   prevPrev -> curr -> prev -> after
				prevNode->mNext = after;
				curr->mNext = prevNode;
				if (prevPrev == 0)
					gModifierRoot = curr;
				else
					prevPrev->mNext = curr;
				// Both rows were already drawn this frame (prev earlier, curr now).
				prev = prevNode;
				walker = after;
			}
			else
			{
				prev = walker;
				walker = walker->mNext;
			}
		}
		else
			if (ret == -1) // delete
			{
				Modifier *t = walker;
				if (prev == 0)
				{
					gModifierRoot = walker->mNext;
				}
				else
				{
					prev->mNext = walker->mNext;
				}
				walker = walker->mNext;
				delete t;
			}
			else // normal op
			{
				prev = walker;
				walker = walker->mNext;
			}
	}
}
