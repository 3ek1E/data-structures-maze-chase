#include "maze.h"

#include <conio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

#define SCORE_FILE "leaderboard.tsv"
#define TICK_MS 125

static HANDLE console;
static DWORD saved_mode;
static bool ansi;

static void console_restore(void)
{
    if (ansi) {
        fputs("\x1b[0m\x1b[?25h", stdout);
        fflush(stdout);
        SetConsoleMode(console, saved_mode);
    }
}

static void console_initialize(void)
{
    console = GetStdHandle(STD_OUTPUT_HANDLE);
    ansi = GetConsoleMode(console, &saved_mode) &&
           SetConsoleMode(console, saved_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    if (ansi) {
        atexit(console_restore);
        fputs("\x1b[0m\x1b[2J\x1b[H\x1b[?25l", stdout);
    }
}

static bool valid_name(const char *name)
{
    size_t length = strlen(name);
    const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-";
    return length > 0 && length < NAME_LEN && strspn(name, allowed) == length;
}

static bool read_name(char player[NAME_LEN])
{
    char line[64];
    puts("MAZE CHASE  /  DATA STRUCTURES");
    for (;;) {
        fputs("Player name (1-15 letters, digits, _ or -, Enter for You): ", stdout);
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin))
            return false;

        size_t end = strcspn(line, "\r\n");
        if (line[end] == '\0' && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF)
                ;
            puts("That name is too long.");
            continue;
        }
        line[end] = '\0';
        if (end == 0)
            strcpy(line, "You");
        if (valid_name(line)) {
            strcpy(player, line);
            return true;
        }
        puts("Use only the listed characters.");
    }
}

static bool load_scores(Leaderboard *board)
{
    leaderboard_init(board);
    FILE *file = fopen(SCORE_FILE, "r");
    if (!file)
        return errno == ENOENT;

    char line[80];
    while (fgets(line, sizeof line, file)) {
        if (!strchr(line, '\n')) {
            int c;
            while ((c = fgetc(file)) != '\n' && c != EOF)
                ;
            continue;
        }

        char *tab = strchr(line, '\t');
        if (!tab)
            continue;
        *tab = '\0';
        if (!valid_name(line) || strspn(tab + 1, "0123456789") == 0)
            continue;

        char *end;
        errno = 0;
        long score = strtol(tab + 1, &end, 10);
        if (errno != 0 || strcmp(end, "\n") != 0 || score > QUEUE_MAX * DOT_SCORE)
            continue;

        LeaderboardEntry entry = {"", (int)score};
        strcpy(entry.name, line);
        leaderboard_insert(board, entry);
    }
    bool read_ok = !ferror(file);
    fclose(file);
    return read_ok;
}

static bool record_score(LeaderboardEntry entry)
{
    char line[64];
    int length = snprintf(line, sizeof line, "%s\t%d\n", entry.name, entry.score);
    HANDLE file = CreateFileA(SCORE_FILE, FILE_APPEND_DATA,
                              FILE_SHARE_READ | FILE_SHARE_WRITE,
                              NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    DWORD written = 0;
    bool success = WriteFile(file, line, (DWORD)length, &written, NULL) &&
                   written == (DWORD)length;
    CloseHandle(file);
    return success;
}

static void status_line(const char *label)
{
    if (ansi)
        printf("\x1b[96m%s\x1b[0m\x1b[K\n", label);
    else
        puts(label);
}

static void draw_game(const Game *game, const char *name, bool paused)
{
    char frame[MAP_ROWS][MAP_COLS];
    memcpy(frame, game->graph.grid, sizeof frame);
    for (const ListNode *node = game->dots.head; node; node = node->next)
        frame[node->pos.r][node->pos.c] = '.';

    for (size_t i = 0; i < GHOST_COUNT; ++i)
        frame[game->ghosts[i].r][game->ghosts[i].c] = (char)('0' + i);
    frame[game->player.r][game->player.c] = 'C';

    if (ansi)
        fputs("\x1b[H", stdout);
    else
        SetConsoleCursorPosition(console, (COORD){0, 0});

    status_line(" MAZE CHASE");
    printf(" %-15s  SCORE %04d   LIVES %d   DOTS %03zu\n\n",
           name, game->score, game->lives, game->dots.count);
    static const char *const ghost_colors[GHOST_COUNT] = {
        "\x1b[91m", "\x1b[95m", "\x1b[92m", "\x1b[96m"
    };

    for (int r = 0; r < MAP_ROWS; ++r) {
        putchar(' ');
        for (int c = 0; c < MAP_COLS; ++c) {
            char cell = frame[r][c];
            if (!ansi) {
                printf("%c ", cell >= '0' && cell < '0' + GHOST_COUNT ? 'G' : cell);
            } else if (cell == '#') {
                fputs("\x1b[44m  \x1b[0m", stdout);
            } else if (cell == 'C') {
                fputs("\x1b[93mC \x1b[0m", stdout);
            } else if (cell >= '0' && cell < '0' + GHOST_COUNT) {
                printf("%sG \x1b[0m", ghost_colors[cell - '0']);
            } else {
                printf("%c ", cell);
            }
        }
        putchar('\n');
    }

    if (paused)
        status_line(" PAUSED  /  Press P to resume");
    else if (game->state == READY)
        status_line(" READY   /  Move to start");
    else
        status_line(" CHASE   /  Collect all dots");
    puts(" WASD / Arrows  Move    P  Pause    Q  End run");
    fflush(stdout);
}

static Direction direction_for_key(int key)
{
    switch (key) {
    case 'w': case 'W': case 256 + 72: return UP;
    case 's': case 'S': case 256 + 80: return DOWN;
    case 'a': case 'A': case 256 + 75: return LEFT;
    case 'd': case 'D': case 256 + 77: return RIGHT;
    default: return STAY;
    }
}

static bool read_controls(Direction *direction, bool *paused)
{
    *direction = STAY;
    while (_kbhit()) {
        int key = _getch();
        if (key == 0 || key == 224)
            key = 256 + _getch();
        if (key == 'q' || key == 'Q')
            return false;
        if (key == 'p' || key == 'P') {
            *paused = !*paused;
            *direction = STAY;
        }
        Direction input = direction_for_key(key);
        if (input != STAY && !*paused)
            *direction = input;
    }
    return true;
}

static int show_results(const Game *game, const char *player)
{
    LeaderboardEntry entry = {"", game->score};
    strcpy(entry.name, player);
    bool completed = game->state == WON || game->state == LOST;
    bool saved = completed && record_score(entry);
    Leaderboard board;
    bool loaded = load_scores(&board);
    if (!loaded)
        leaderboard_init(&board);
    if (completed && (!saved || !loaded))
        leaderboard_insert(&board, entry);

    if (ansi)
        fputs("\x1b[2J\x1b[H", stdout);
    status_line(" MAZE CHASE  /  RESULTS");
    const char *result = "Run ended";
    if (game->state == WON)
        result = "Maze cleared";
    else if (game->state == LOST)
        result = "Game over";
    printf(" %s  |  %s  |  Score %d  |  Dots left %zu\n\n",
           result, player, game->score, game->dots.count);
    if (completed && !saved)
        puts(" Score could not be saved.");
    if (!loaded)
        puts(" Score history could not be read.");
    if (!completed)
        puts(" Only completed runs are recorded.");

    status_line(" LEADERBOARD  /  TOP 10");
    if (board.count == 0)
        puts(" No completed runs yet.");
    for (size_t i = 0; i < board.count; ++i)
        printf(" %2zu. %-15s %5d\n", i + 1, board.entries[i].name, board.entries[i].score);

    putchar('\n');
    status_line(" SKILL TREE");
    BinaryTreeNode *skills = BinaryTree_sample();
    if (!skills) {
        fputs("Could not allocate the skill tree.\n", stderr);
        return EXIT_FAILURE;
    }
    BinaryTree_preorder(skills, stdout);
    TreeStats stats = BinaryTree_stats(skills);
    printf(" Nodes %d   Depth %d   Leaves %d\n\n", stats.nodes, stats.depth, stats.leaves);
    BinaryTree_free(skills);
    fputs(" Enter  Close results\n", stdout);
    fflush(stdout);
    while (_getch() != '\r')
        ;
    return EXIT_SUCCESS;
}

int main(void)
{
    static char output_buffer[16384];
    setvbuf(stdout, output_buffer, _IOFBF, sizeof output_buffer);

    char player[NAME_LEN];
    if (!read_name(player))
        return EXIT_SUCCESS;

    Game game;
    if (!game_init(&game)) {
        fputs("Could not allocate the maze's dot list.\n", stderr);
        return EXIT_FAILURE;
    }

    console_initialize();
    bool paused = false;
    draw_game(&game, player, paused);
    while (game.state != WON && game.state != LOST) {
        Sleep(TICK_MS);
        Direction direction;
        bool was_paused = paused;
        if (!read_controls(&direction, &paused))
            break;
        bool update_game = !paused && (game.state == PLAYING || direction != STAY);
        if (update_game)
            game_step(&game, direction);
        if (update_game || was_paused != paused)
            draw_game(&game, player, paused);
    }

    int result = show_results(&game, player);
    game_destroy(&game);
    return result;
}
