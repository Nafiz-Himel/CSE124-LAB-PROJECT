#ifndef LIST_H
#define LIST_H

#include <stddef.h>

/*
 * Generic singly-linked list utilities.
 * Each node struct must have a `nxt` pointer field.  The byte offset of
 * `nxt` within the struct is passed explicitly so the same code works for
 * Admin, Student, Advisor, Batch, Section, Course, Prerequisite,
 * Registration, WaitQueue, HistoryNode, RegistrationRequest, SectionRequest,
 * Payment, GradeRecord, WaitNode, etc.
 */

/* Return address of the `nxt` pointer inside `node`. */
static inline void **list_nxt_ptr(void *node, size_t nxt_offset)
{
    return (void **)((unsigned char *)node + nxt_offset);
}

/* Append `node` to the end of the singly-linked list pointed to by `head`. */
void list_append(void **head, void *node, size_t nxt_offset);

/* Return the first node for which `match(node, key)` is non-zero, or NULL. */
void *list_find(void *head,
                int (*match)(const void *node, const void *key),
                const void *key,
                size_t nxt_offset);

/* Delete the first node matching `key`, freeing it with `free_node`.
   Returns 1 if a node was deleted, 0 otherwise. */
int list_delete(void **head,
                int (*match)(const void *node, const void *key),
                const void *key,
                void (*free_node)(void *node),
                size_t nxt_offset);

/* Free every node in the list using `free_node`. */
void list_free_all(void **head, void (*free_node)(void *node), size_t nxt_offset);

/* Return the number of nodes in the list. */
int list_count(void *head, size_t nxt_offset);

#endif
