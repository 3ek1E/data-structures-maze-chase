#include "maze.h"

#include <string.h>

/* Original maze. A period is an initial dot and a space is open ground. */
static const char layout[MAP_ROWS][MAP_COLS + 1] = {
    "#########################",
    "#..........#............#",
    "#.##.#####.#.####.####..#",
    "#....#.....#....#....#..#",
    "####.#.###.####.####.#..#",
    "#....#...#......#.......#",
    "#.######.#.####.#.###.###",
    "#........#.#......#.....#",
    "#.###.####.#.######.###.#",
    "#...#.#....#........#...#",
    "#.#.#.#..... .......#.#.#",
    "#.#...#..######.###...#.#",
    "#.#####.......#...#####.#",
    "#.......###.#.###.......#",
    "###.###.#...#...#.###.###",
    "#.....#...#####.#.#.....#",
    "#.###.###.....#...#.###.#",
    "#...#.....###.#####.#...#",
    "#.#.#######.#.......#.#.#",
    "#...........#...........#",
    "#########################",
};

static const Point player_start = {10, 12};
static const Point ghost_starts[GHOST_COUNT] = {
    {1, 1}, {1, 23}, {19, 1}, {19, 23}
};

static void reset_positions(Game *game)
{
    game->player = player_start;
    memcpy(game->ghosts, ghost_starts, sizeof ghost_starts);
    game->ghost_ticks = 0;
    game->moving = game->requested = STAY;
    game->state = READY;
}

bool game_init(Game *game)
{
    LinkedList_init(&game->dots);
    game->score = 0;
    game->lives = STARTING_LIVES;
    reset_positions(game);

    for (int r = 0; r < MAP_ROWS; ++r) {
        for (int c = 0; c < MAP_COLS; ++c) {
            game->graph.grid[r][c] = layout[r][c] == '#' ? '#' : ' ';
            if (layout[r][c] == '.' && !LinkedList_insert(&game->dots, (Point){r, c})) {
                game_destroy(game);
                return false;
            }
        }
    }
    return true;
}

void game_destroy(Game *game)
{
    LinkedList_free(&game->dots);
}

static Point next_position(Point pos, Direction direction)
{
    static const Point offsets[] = {
        [STAY] = {0, 0}, [UP] = {-1, 0}, [DOWN] = {1, 0},
        [LEFT] = {0, -1}, [RIGHT] = {0, 1}
    };
    return (Point){pos.r + offsets[direction].r, pos.c + offsets[direction].c};
}

static bool player_hits_ghost(const Game *game)
{
    for (size_t i = 0; i < GHOST_COUNT; ++i) {
        if (same_point(game->player, game->ghosts[i]))
            return true;
    }
    return false;
}

static void lose_life(Game *game)
{
    if (--game->lives == 0)
        game->state = LOST;
    else
        reset_positions(game);
}

void game_step(Game *game, Direction direction)
{
    if (game->state == WON || game->state == LOST)
        return;

    if (direction != STAY)
        game->requested = direction;
    if (game->state == READY) {
        if (game->requested == STAY ||
            !graph_walkable(&game->graph, next_position(game->player, game->requested)))
            return;
        game->state = PLAYING;
    }

    /* Keep a requested turn until the player reaches an open crossing. */
    Point turn = next_position(game->player, game->requested);
    if (graph_walkable(&game->graph, turn))
        game->moving = game->requested;

    Point next = next_position(game->player, game->moving);
    if (graph_walkable(&game->graph, next))
        game->player = next;

    if (player_hits_ghost(game)) {
        lose_life(game);
        return;
    }

    if (LinkedList_remove(&game->dots, game->player))
        game->score += DOT_SCORE;
    if (game->dots.count == 0) {
        game->state = WON;
        return;
    }

    if (++game->ghost_ticks == GHOST_INTERVAL) {
        game->ghost_ticks = 0;
        for (size_t i = 0; i < GHOST_COUNT; ++i) {
            Point path[QUEUE_MAX];
            int length = graph_bfs(&game->graph, game->ghosts[i], game->player, path);
            if (length > 1)
                game->ghosts[i] = path[1];
        }
        if (player_hits_ghost(game))
            lose_life(game);
    }
}
