/*
 * history.c - the calculation history, as a doubly linked list.
 *
 *   head (newest)  <->  ...  <->  tail (oldest)
 *
 * A new calculation is added at the head. When there are more than
 * CW_HISTORY_MAX entries, the oldest one (the tail) is removed and freed.
 * The links in both directions let the history be walked forwards and
 * backwards, like scrolling up and down on the calculator.
 */
#include "cw.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static HistNode *head = NULL, *tail = NULL;
static int count = 0;

void hist_add(const char *expr, const char *result)
{
    HistNode *node = (HistNode *)malloc(sizeof *node);
    if (!node) return;
    snprintf(node->expr, sizeof node->expr, "%s", expr);
    snprintf(node->result, sizeof node->result, "%s", result);

    node->prev = NULL;
    node->next = head;
    if (head) head->prev = node;
    head = node;
    if (!tail) tail = node;
    count++;

    if (count > CW_HISTORY_MAX) {          /* drop the oldest entry */
        HistNode *old = tail;
        tail = old->prev;
        tail->next = NULL;
        free(old);
        count--;
    }
}

HistNode *hist_first(void) { return head; }
int hist_count(void) { return count; }

void hist_clear(void)
{
    HistNode *node = head;
    while (node) {
        HistNode *next = node->next;
        free(node);
        node = next;
    }
    head = tail = NULL;
    count = 0;
}
