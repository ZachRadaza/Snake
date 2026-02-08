#include <iostream>
#include <chrono>
#include <thread>
#include <deque>
#include <ncurses.h>
#include <unordered_set>
#include <string>
#include <random>
#include <iterator>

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

template <typename Set>
auto random_element(const Set& set){
    if(set.empty()) 
        throw std::runtime_error("empty set");

    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<size_t> dist(0, set.size() - 1);

    auto it = set.begin();
    std::advance(it, dist(rng));

    return *it;
}

class Game{
private:
    int screenWidth, screenHeight;
    Box **screenInfo;
    std::deque<Box *> snake;
    std::unordered_set<Box *> emptyBoxes;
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

    Box* handleMovement(){
        Box *snakeHead = snake.at(0);
        Box *newHead;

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

        return newHead;
    }

    void generateApple(){
        apple = nullptr;
        int i = 0;

        if(!emptyBoxes.size())
            return;

        apple = random_element(emptyBoxes);

        apple->state = BoxState::Apple;
    }

    bool update(){
        int input = getch();
        BoxState oldBoxState;
        Box *newHead;

        if(!processInput(input))
            return false;

        newHead = handleMovement();

        oldBoxState = newHead->state;
        newHead->state = BoxState::Snake;
        newHead->life = score + 1;

        emptyBoxes.erase(newHead);
        snake.push_front(newHead);

        if(oldBoxState == BoxState::Apple){
            ++score;

            generateApple();
        } else if(oldBoxState == BoxState::Snake){
            std::this_thread::sleep_for(std::chrono::seconds(2));

            return false;
        } else {
            for(int i = 0; i < snake.size(); ++i){
                --snake.at(i)->life;
            
                if(snake.at(i)->life == 0){
                    snake.at(i)->state = BoxState::Empty;
                    emptyBoxes.insert(snake.at(i));

                    snake.pop_back();
                }
            }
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
            mvprintw(printedCol, printedRow, "o");
        }

        mvprintw(apple->x + 2, apple->y + 1, "A");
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
        emptyBoxes(),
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

                if(!(i == screenWidth / 2 && j == screenHeight / 2))
                    emptyBoxes.insert(&screenInfo[i][j]);
            }
        }

        Box *startSnake = &screenInfo[screenWidth / 2][screenHeight / 2];
        startSnake->state = BoxState::Empty;
        startSnake->life = 1;
        snake.push_front(startSnake);

        generateApple();
    }

    Game(int screenWidth, int screenHeight)
        : screenWidth(screenWidth), 
        screenHeight(screenHeight), 
        screenInfo(new Box*[screenWidth]), 
        snake(), 
        emptyBoxes(),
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
        startSnake->state = BoxState::Empty;
        snake.push_front(startSnake);

        generateApple();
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