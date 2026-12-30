#ifndef MAZE_H
#define MAZE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum {
    MAP_ROWS = 21,
    MAP_COLS = 25,
    QUEUE_MAX = MAP_ROWS * MAP_COLS,
    GHOST_COUNT = 4,
    NAME_LEN = 16,
    LEADERBOARD_CAPACITY = 10,
    DOT_SCORE = 10,
    STARTING_LIVES = 3,
    GHOST_INTERVAL = 4
};

typedef struct { int r, c; } Point;

static inline bool same_point(Point a, Point b)
{
    return a.r == b.r && a.c == b.c;
}

typedef struct {
    Point data[QUEUE_MAX];
    size_t front, rear, count;
} Queue;

void queue_init(Queue *queue);
bool queue_empty(const Queue *queue);
bool queue_full(const Queue *queue);
bool queue_push(Queue *queue, Point point);
bool queue_pop(Queue *queue, Point *point);

typedef struct ListNode {
    Point pos;
    struct ListNode *next;
} ListNode;

typedef struct {
    ListNode *head;
    size_t count;
} LinkedList;

void LinkedList_init(LinkedList *list);
bool LinkedList_insert(LinkedList *list, Point pos);
bool LinkedList_remove(LinkedList *list, Point pos);
void LinkedList_free(LinkedList *list);

typedef struct { char grid[MAP_ROWS][MAP_COLS]; } Graph;

bool graph_walkable(const Graph *graph, Point point);
/* An optional path buffer holds QUEUE_MAX points. Length includes the start. */
int graph_bfs(const Graph *graph, Point start, Point target, Point *path);

typedef struct {
    char name[NAME_LEN];
    int score;
} LeaderboardEntry;

typedef struct {
    LeaderboardEntry entries[LEADERBOARD_CAPACITY];
    size_t count;
} Leaderboard;

void leaderboard_init(Leaderboard *board);
void leaderboard_insert(Leaderboard *board, LeaderboardEntry entry);
void leaderboard_sort(Leaderboard *board);

typedef struct BinaryTreeNode {
    char name[NAME_LEN];
    struct BinaryTreeNode *left, *right;
} BinaryTreeNode;

typedef struct { int nodes, depth, leaves; } TreeStats;

BinaryTreeNode *BinaryTree_create(const char *name);
BinaryTreeNode *BinaryTree_sample(void);
void BinaryTree_preorder(const BinaryTreeNode *root, FILE *out);
TreeStats BinaryTree_stats(const BinaryTreeNode *root);
void BinaryTree_free(BinaryTreeNode *root);

typedef enum { STAY, UP, DOWN, LEFT, RIGHT } Direction;
typedef enum { READY, PLAYING, WON, LOST } GameState;

typedef struct {
    Graph graph;
    LinkedList dots;
    Point player;
    Point ghosts[GHOST_COUNT];
    int score, lives;
    unsigned int ghost_ticks;
    Direction moving, requested;
    GameState state;
} Game;

bool game_init(Game *game);
void game_destroy(Game *game);
void game_step(Game *game, Direction direction);

#endif
