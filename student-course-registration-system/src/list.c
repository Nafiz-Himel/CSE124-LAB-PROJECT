#include "../include/list.h"
#include <stdlib.h>

void list_append(void **head, void *node, size_t nxt_offset)
{
    void **nxt = list_nxt_ptr(node, nxt_offset);
    *nxt = NULL;

    if (*head == NULL)
    {
        *head = node;
        return;
    }

    void *temp = *head;
    while (*list_nxt_ptr(temp, nxt_offset) != NULL)
        temp = *list_nxt_ptr(temp, nxt_offset);

    *list_nxt_ptr(temp, nxt_offset) = node;
}

void *list_find(void *head,
                int (*match)(const void *node, const void *key),
                const void *key,
                size_t nxt_offset)
{
    void *temp = head;
    while (temp != NULL)
    {
        if (match(temp, key))
            return temp;
        temp = *list_nxt_ptr(temp, nxt_offset);
    }
    return NULL;
}

int list_delete(void **head,
                int (*match)(const void *node, const void *key),
                const void *key,
                void (*free_node)(void *node),
                size_t nxt_offset)
{
    void *temp = *head;
    void *prev = NULL;

    while (temp != NULL)
    {
        if (match(temp, key))
        {
            if (prev != NULL)
                *list_nxt_ptr(prev, nxt_offset) = *list_nxt_ptr(temp, nxt_offset);
            else
                *head = *list_nxt_ptr(temp, nxt_offset);

            if (free_node)
                free_node(temp);
            else
                free(temp);
            return 1;
        }
        prev = temp;
        temp = *list_nxt_ptr(temp, nxt_offset);
    }
    return 0;
}

void list_free_all(void **head, void (*free_node)(void *node), size_t nxt_offset)
{
    void *temp = *head;
    while (temp != NULL)
    {
        void *next = *list_nxt_ptr(temp, nxt_offset);
        if (free_node)
            free_node(temp);
        else
            free(temp);
        temp = next;
    }
    *head = NULL;
}

int list_count(void *head, size_t nxt_offset)
{
    int count = 0;
    void *temp = head;
    while (temp != NULL)
    {
        count++;
        temp = *list_nxt_ptr(temp, nxt_offset);
    }
    return count;
}
