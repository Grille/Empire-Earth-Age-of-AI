// LISTS THAT GROW (the player 2026-12-20: fixed lists kept running over in long games - the rule that walks the hurt to
// a Hospital knew a player's first 16 of 20). A list is a pointer and the count beside it, `static ivec2 *hosp; int
// nh = 0;`, read as an array is: hosp[i], i < nh. list_add(hosp, nh, p) appends and makes room by doubling - its room
// stands before the first element, so there is no third name to keep - and the memory stays for the next time: count
// from 0 again, never clear the pointer. list_room(hosp, nh + 1) only makes the room (0: no memory, the old elements
// kept), for an element filled in by hand and for arrays side by side under one count.
// For what is gathered from the map (units, buildings, places), never a [64] with "&& n < 64": what doesn't fit is
// left out unnoticed. A fixed array stays right where the number IS the rule (the 16 nearest) and in what a save holds
// as it lies in memory (persist.c: there the list would be a pointer).
// The pointer is a static or a field of one: NULL before the first element (none may be read then), one thread's own;
// list_free before the struct holding it is zeroed. `sizeof list` is a pointer's.

#define LIST_HEAD 16   // before the elements: the room (an int), the elements 8 bytes aligned as malloc's
internal int list_room_(void **p, size_t need, size_t size) {
    int *h = *p ? (int *)(void *)((char *)*p - LIST_HEAD) : NULL;
    size_t cap = h ? (size_t)*h : 0, c = cap ? cap : 16;
    if (need <= cap) return 1;
    while (c < need) c *= 2;
    h = (int *)realloc(h, LIST_HEAD + c * size);
    if (!h) return 0;
    *h = (int)c;
    *p = (char *)h + LIST_HEAD;
    return 1;
}
#define list_room(a, need) list_room_((void **)&(a), (size_t)(need), sizeof *(a))
#define list_add(a, n, ...) ((void)(list_room(a, (n) + 1) && ((a)[(n)++] = (__VA_ARGS__), 1)))   // no memory: left out
#define list_free(a) ((void)((a) ? (free((char *)(a) - LIST_HEAD), (a) = NULL, 0) : 0))
