#include "maze.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static void test_queue(void)
{
    Queue queue;
    Point point;
    queue_init(&queue);
    assert(queue_empty(&queue) && !queue_pop(&queue, &point));
    for (int i = 0; i < QUEUE_MAX; ++i)
        assert(queue_push(&queue, (Point){i, 0}));
    assert(queue_full(&queue) && !queue_push(&queue, (Point){0, 0}));

    for (int i = 0; i < QUEUE_MAX / 2; ++i) {
        assert(queue_pop(&queue, &point) && point.r == i);
        assert(queue_push(&queue, (Point){i + QUEUE_MAX, 0}));
    }
    for (int i = QUEUE_MAX / 2; i < QUEUE_MAX + QUEUE_MAX / 2; ++i)
        assert(queue_pop(&queue, &point) && point.r == i);
    assert(queue_empty(&queue));
    puts("PASS  Circular queue: FIFO, full, empty, wraparound");
}

static void test_list(void)
{
    LinkedList list;
    Point tail = {1, 1}, middle = {1, 2}, head = {1, 3};
    LinkedList_init(&list);
    assert(LinkedList_insert(&list, tail));
    assert(LinkedList_insert(&list, middle));
    assert(LinkedList_insert(&list, head));
    assert(list.count == 3 && same_point(list.head->pos, head));
    assert(LinkedList_remove(&list, middle));
    assert(!LinkedList_remove(&list, middle) && list.count == 2);
    assert(same_point(list.head->next->pos, tail));
    assert(LinkedList_remove(&list, tail));
    assert(LinkedList_remove(&list, head));
    assert(list.count == 0 && list.head == NULL);
    assert(LinkedList_insert(&list, middle));
    LinkedList_free(&list);
    assert(list.count == 0 && list.head == NULL);
    puts("PASS  Dot list: insert, traverse, remove, count, free");
}

static void test_bfs(void)
{
    Graph graph;
    memset(&graph, '#', sizeof graph);
    Point corridor[] = {{1, 1}, {2, 1}, {3, 1}, {3, 2}, {3, 3}, {2, 3}, {1, 3}};
    for (size_t i = 0; i < sizeof corridor / sizeof corridor[0]; ++i)
        graph.grid[corridor[i].r][corridor[i].c] = ' ';
    graph.grid[6][6] = ' ';

    Point start = {1, 1}, goal = {1, 3}, path[QUEUE_MAX];
    assert(graph_bfs(&graph, start, goal, path) == 7);
    for (int i = 0; i < 7; ++i)
        assert(same_point(path[i], corridor[i]));
    assert(graph_bfs(&graph, start, goal, NULL) == 7);
    assert(graph_bfs(&graph, start, start, path) == 1 && same_point(path[0], start));
    assert(graph_bfs(&graph, start, (Point){6, 6}, path) == 0);
    assert(graph_bfs(&graph, start, (Point){1, 2}, path) == 0);
    assert(graph_bfs(&graph, (Point){-1, 6}, goal, path) == 0);
    puts("PASS  BFS: wall detour, path order, same point, unreachable, invalid");
}

static void test_leaderboard(void)
{
    Leaderboard board;
    leaderboard_init(&board);
    leaderboard_insert(&board, (LeaderboardEntry){"First", 50});
    leaderboard_insert(&board, (LeaderboardEntry){"Second", 50});
    leaderboard_insert(&board, (LeaderboardEntry){"High", 100});
    assert(strcmp(board.entries[0].name, "High") == 0);
    assert(strcmp(board.entries[1].name, "First") == 0);
    assert(strcmp(board.entries[2].name, "Second") == 0);

    for (int i = 3; i < LEADERBOARD_CAPACITY; ++i)
        leaderboard_insert(&board, (LeaderboardEntry){"Lower", i});
    assert(board.entries[LEADERBOARD_CAPACITY - 1].score == 3);
    leaderboard_insert(&board, (LeaderboardEntry){"Cutoff", 3});
    assert(strcmp(board.entries[LEADERBOARD_CAPACITY - 1].name, "Lower") == 0);
    leaderboard_insert(&board, (LeaderboardEntry){"NewTop", 200});
    assert(board.count == LEADERBOARD_CAPACITY && board.entries[0].score == 200);
    assert(board.entries[LEADERBOARD_CAPACITY - 1].score == 4);
    puts("PASS  Leaderboard: descending order, stable ties, top 10");
}

static void test_tree(void)
{
    TreeStats empty = BinaryTree_stats(NULL);
    assert(empty.nodes == 0 && empty.depth == 0 && empty.leaves == 0);
    BinaryTreeNode *root = BinaryTree_sample();
    assert(root != NULL);
    TreeStats stats = BinaryTree_stats(root);
    assert(stats.nodes == 7 && stats.depth == 3 && stats.leaves == 4);

    FILE *out = tmpfile();
    assert(out != NULL);
    BinaryTree_preorder(root, out);
    rewind(out);
    char text[256] = {0};
    fread(text, 1, sizeof text - 1, out);
    assert(strcmp(text, "RootSkill\n  L-- Attack\n    L-- Accelerate\n"
                        "    R-- More One Life\n  R-- Defense\n"
                        "    L-- Cross Wall\n    R-- Unbeatable\n") == 0);
    fclose(out);
    BinaryTree_free(root);

    root = BinaryTree_create("Parent");
    assert(root != NULL);
    root->right = BinaryTree_create("Right");
    assert(root->right != NULL);
    stats = BinaryTree_stats(root);
    assert(stats.nodes == 2 && stats.depth == 2 && stats.leaves == 1);
    BinaryTree_free(root);
    puts("PASS  Skill tree: preorder, full and single-branch trees, empty tree");
}

static void test_game(void)
{
    Game game;
    assert(game_init(&game));
    size_t initial_dots = game.dots.count;
    Point start = game.player;
    assert(initial_dots == 266 && game.lives == STARTING_LIVES);
    for (const ListNode *node = game.dots.head; node; node = node->next)
        assert(graph_bfs(&game.graph, start, node->pos, NULL) > 0);

    Point ghost_starts[GHOST_COUNT];
    memcpy(ghost_starts, game.ghosts, sizeof ghost_starts);
    assert(game.requested == STAY);
    game_step(&game, DOWN);
    assert(game.state == READY && same_point(game.player, start));
    game_step(&game, RIGHT);
    assert(game.score == DOT_SCORE && game.dots.count == initial_dots - 1);
    game_step(&game, LEFT);
    assert(game.score == DOT_SCORE && same_point(game.player, start));
    game_step(&game, UP);
    game_step(&game, RIGHT);
    for (size_t i = 0; i < GHOST_COUNT; ++i) {
        int before = graph_bfs(&game.graph, ghost_starts[i], game.player, NULL);
        int after = graph_bfs(&game.graph, game.ghosts[i], game.player, NULL);
        assert(after == before - 1);
    }

    size_t before_collision = game.dots.count;
    int score_before_collision = game.score;
    Point right_of_start = {start.r, start.c + 1};
    game.ghosts[0] = game.ghosts[1] = (Point){game.player.r, game.player.c + 1};
    game_step(&game, RIGHT);
    assert(game.state == READY && game.lives == STARTING_LIVES - 1);
    assert(same_point(game.player, start) && game.score == score_before_collision);
    assert(game.dots.count == before_collision);

    game.lives = 1;
    game.ghosts[0] = right_of_start;
    game_step(&game, RIGHT);
    assert(game.state == LOST && game.lives == 0);
    game_step(&game, LEFT);
    assert(game.state == LOST && same_point(game.player, right_of_start));
    game_destroy(&game);

    assert(game_init(&game));
    LinkedList_free(&game.dots);
    assert(LinkedList_insert(&game.dots, right_of_start));
    game_step(&game, RIGHT);
    assert(game.state == WON && game.score == DOT_SCORE && game.dots.count == 0);
    game_destroy(&game);
    puts("PASS  Game: reachable dots, wall, scoring, ghost steps, respawn, loss, win");
}

int main(void)
{
    test_queue();
    test_list();
    test_bfs();
    test_leaderboard();
    test_tree();
    test_game();
    puts("All 6 test groups passed.");
    return EXIT_SUCCESS;
}
