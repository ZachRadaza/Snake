#include <iostream>
#include <chrono>
#include <thread>
#include <deque>
#include <ncurses.h>


enum class BoxState{
    Empty,
    Snake,
    Apple
};

enum class Direction{
    Up,
    Right,
    Down,
    Left
};

struct Box{
    BoxState state;
    int life;
    int x;
    int y;
};



class Game{
private:
    int screenWidth, screenHeight;
    Box **screenInfo;
    std::deque<Box *> snake;
    Box *apple;
    Direction currentDirection;
    int score;

    void initializeNCurse(){
        initscr();
        cbreak();
        noecho();
        keypad(stdscr, TRUE);
        nodelay(stdscr, TRUE);
        curs_set(0);
    }

    bool processInput(int input){
        switch(input){
            case 'w':
                currentDirection = Direction::Up;
                break;
            case 'a':
                currentDirection = Direction::Left;
                break;
            case 's':
                currentDirection = Direction::Down;
                break;
            case 'd':
                currentDirection = Direction::Right;
                break;
            case 'q':
                return false;
            default:
                break;
        }

        return true;
    }

    bool update(){
        int input = getch();
        Box *snakeHead = snake.at(0);
        Box *newHead;

        if(!processInput(input))
            return false;

        switch(currentDirection){
            case Direction::Up:
                if(snakeHead->x - 1 >= 0)
                    newHead = &screenInfo[snakeHead->y][snakeHead->x - 1];
                else
                    newHead = &screenInfo[snakeHead->y][screenHeight - 1];
                break;
            case Direction::Down:
                if(snakeHead->x + 1 < screenHeight)
                    newHead = &screenInfo[snakeHead->y][snakeHead->x + 1];
                else
                    newHead = &screenInfo[snakeHead->y][0];
                break;
            case Direction::Left:
                if(snakeHead->y - 1 >= 0)
                    newHead = &screenInfo[snakeHead->y - 1][snakeHead->x];
                else
                    newHead = &screenInfo[screenWidth - 1][snakeHead->x];
                break;
            case Direction::Right:
                if(snakeHead->y + 1 < screenWidth)
                    newHead = &screenInfo[snakeHead->y + 1][snakeHead->x];
                else
                    newHead = &screenInfo[0][snakeHead->x];
                break;
            default:
                break;
        }

        newHead->state = BoxState::Snake;
        newHead->life = score + 1;

        snake.push_front(newHead);

        for(int i = 0; i < snake.size(); ++i){
            --snake.at(i)->life;

            if(snake.at(i)->life == 0)
                snake.pop_back();
        }
        
        return true;
    }

    void draw(){
        Box *snakePart;

        erase();

        mvprintw(0, 0, "Score: %d", score);
        mvprintw(0, screenWidth / 2, "Snake");
        mvprintw(0, screenWidth - 8, "W,A,S,D");

        for(int i = 0 ; i < screenWidth + 2; ++i){
            mvprintw(1, i, "-");
            mvprintw(screenHeight + 2, i, "-");
        }

        for(int i = 0; i < screenHeight; ++i){
            int currentCol = i + 2;
            mvprintw(currentCol, 0, "|");
            mvprintw(currentCol, screenWidth + 1, "|");
        }

        for(int i = 0; i < snake.size(); ++i){
            snakePart = snake.at(i);
            int printedCol = snakePart->x + 2;
            int printedRow = snakePart->y + 1;
            mvprintw(snakePart->x + 2, printedRow, "o");
        }
    }

    void gameLoop(){
        initializeNCurse();
        bool alive = true;
        const int fps = 10;
        const int frameLength = 1000 / fps;

        while(alive){
            if(!update())
                alive = false;

            draw();

            std::this_thread::sleep_for(std::chrono::milliseconds(frameLength));
        }

        endwin();
    }

public:
    Game()
        : screenWidth(50), 
        screenHeight(25), 
        screenInfo(new Box*[screenWidth]), 
        apple(nullptr),
        snake(), 
        currentDirection(Direction::Right),
        score(0) 
    {

        for(int i = 0; i < screenWidth; ++i){
            screenInfo[i] = new Box[screenHeight];

            for(int j = 0; j < screenHeight; ++j){
                screenInfo[i][j] = Box{ 
                    BoxState::Apple, 
                    0,
                    j,
                    i
                };
            }
        }

        Box *startSnake = &screenInfo[screenWidth / 2][screenHeight / 2];
        startSnake->state = BoxState::Snake;
        startSnake->life = 1;
        snake.push_front(startSnake);
    }

    Game(int screenWidth, int screenHeight)
        : screenWidth(screenWidth), 
        screenHeight(screenHeight), 
        screenInfo(new Box*[screenWidth]), 
        snake(), 
        apple(nullptr),
        currentDirection(Direction::Right),
        score(0)
    {

        for(int i = 0; i < screenWidth; ++i){
            screenInfo[i] = new Box[screenHeight];

            for(int j = 0; j < screenHeight; ++j){
                screenInfo[i][j] = Box{ 
                    BoxState::Empty, 
                    0,
                    j,
                    i
                };
            }
        }

        Box *startSnake = &screenInfo[screenWidth / 2][screenHeight / 2];
        startSnake->state = BoxState::Snake;
        snake.push_front(startSnake);
    }

    ~Game(){
        for(int i = 0; i < screenHeight; ++i) {
            delete screenInfo[i];
        }
        delete[] screenInfo;
    }

    void start(){
        gameLoop();
    }

};

int main(){
    Game game;

    game.start();

    return 0;
}