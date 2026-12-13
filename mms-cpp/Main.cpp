#include <iostream>
#include <string>

#include "API.h"

const int QUEUE_MAX = 256;
const int MAZE_SIZE = 16;
const int MAX_COST = 255;

char dir_chars[4] = {'n', 'e', 's', 'w'};

int dir_mask[4] = {0b1000, 0b0100, 0b0010, 0b0001};

struct Coord {
    int x;
    int y;
};

enum Direction {
    NORTH = 0,
    EAST = 1,
    SOUTH = 2,
    WEST = 3
};

enum DirectionBitmask {
    NORTH_MASK = 0b1000,
    EAST_MASK  = 0b0100,
    SOUTH_MASK = 0b0010,
    WEST_MASK  = 0b0001
};

struct Cell {
    Coord pos;
    Direction dir;
    bool blocked;
};

struct Maze {
    Coord mousePos;
    Direction mouseDir;
    int distances[MAZE_SIZE][MAZE_SIZE];
    int cellWalls[MAZE_SIZE][MAZE_SIZE];
    Coord* goalPos;
};

struct CellList {
    int size;
    Cell* cells;
};

struct Queue {
    Coord array[QUEUE_MAX];
    int head = 0;
    int tail = 0;
};

void log(const std::string& text) {
    std::cerr << text << std::endl;
}


bool isGoal(Coord c, Coord* goal, int goalSize) {
    // checks if the current position is inside the goal
    for (int i = 0; i < goalSize; i++) {
        if ((c.x == goal[i].x) && (c.y == goal[i].y))
            return true;
    }

    return false;
}


void updateSimulator(Maze maze) {
    // updates distance and cell wall information to display onto the simulator
    for (int x = 0; x < MAZE_SIZE; x++) {
        for (int y = 0; y < MAZE_SIZE; y++) {
            API::setText(x, y, std::to_string(maze.distances[x][y]));

            if (maze.cellWalls[x][y] & NORTH_MASK)
                API::setWall(x, y, dir_chars[NORTH]);

            if (maze.cellWalls[x][y] & EAST_MASK)
                API::setWall(x, y, dir_chars[EAST]);

            if (maze.cellWalls[x][y] & SOUTH_MASK)
                API::setWall(x, y, dir_chars[SOUTH]);

            if (maze.cellWalls[x][y] & WEST_MASK)
                API::setWall(x, y, dir_chars[WEST]);
        }
    }
}

void updateMousePos(Coord* pos, Direction dir) {
    // updates the mouse position by one depending on the direction
    if (dir == NORTH)
        ++pos->y;
    else if (dir == EAST)
        ++pos->x;
    else if (dir == SOUTH)
        --pos->y;
    else if (dir == WEST)
        --pos->x;
}

Direction clockwiseStep(Direction dir) {
    // updates the Direction with (cur_dir + 1) % 4 and rotates the mouse
    Direction result = static_cast<Direction>((dir + 1) % 4);
    return result;
}

Direction counterClockwiseStep(Direction dir) {
    // updates the Direction with (cur_dir + 3) % 4 and rotates the mouse
    Direction result = static_cast<Direction>((dir + 3) % 4);
    return result;
}

Direction backwardStep(Direction dir) {
    // updates the Direction with (cur_dir + 2) % 4 and rotates the mouse
    Direction result = static_cast<Direction>((dir + 2) % 4);
    return result;
}

void turnLeft() {
    // turns the API mouse left
    API::turnLeft();
}

void turnRight() {
    // turns the API mouse right
    API::turnRight();
}

void turnAround() {
    // turns the API mouse 180 degrees
    API::turnLeft();
    API::turnLeft();
}


CellList* getNeighborCells(Maze* maze, Coord c) {
    // returns a dynamic array of Cell objects of the adjecent cells from Coord c
    // index is for the dynamic array index of Cell*
    CellList* cellList = (CellList *)malloc(sizeof(CellList));

    Coord north = {c.x, c.y + 1};
    Coord east = {c.x + 1, c.y};
    Coord south = {c.x, c.y - 1};
    Coord west {c.x - 1, c.y};

    // using if statements to find the number of adjacent cells in the Coord
    // checks for edges, corner, or middle cells
    int adjCells;
    if ((c.x == 0 || c.x == 15) && (c.y == 0 || c.y == 15)) // corner case
        adjCells = 2;
    else if (c.x == 0 || c.x == 15 || c.y == 0 || c.y == 15) // edge case
        adjCells = 3;
    else            // middle 
        adjCells = 4;

    cellList->size = adjCells;
    cellList->cells = (Cell *)malloc(adjCells * sizeof(Cell));

    // this will check if each adjacent cell side is valid, then add its Pos, Direction, and blocked
    // attributes to the Cell*, then increment the index by 1 to the next cell side
    bool block;
    int index = 0;
    if ((north.x != -1 && north.x != 16) && (north.y != -1 && north.y != 16)) {
        block = maze->cellWalls[c.x][c.y] & NORTH_MASK;
        cellList->cells[index] = {north, NORTH, block};
        index++;
    }

    if ((east.x != -1 && east.x != 16) && (east.y != -1 && east.y != 16)) {
        block = maze->cellWalls[c.x][c.y] & EAST_MASK;
        cellList->cells[index] = {east, EAST, block};
        index++;
    }

    if ((south.x != -1 && south.x != 16) && (south.y != -1 && south.y != 16)) {
        block = maze->cellWalls[c.x][c.y] & SOUTH_MASK;
        cellList->cells[index] = {south, SOUTH, block};
        index++;
    }

    if ((west.x != -1 && west.x != 16) && (west.y != -1 && west.y != 16)) {
        block = maze->cellWalls[c.x][c.y] & WEST_MASK;
        cellList->cells[index] = {west, WEST, block};
    }
    //std::cerr << '\n';
    return cellList;
}


void scanWalls(Maze* maze) {
    // scans for all the walls surrounding Coord c and adds the info to the cellWalls array
    int x = maze->mousePos.x;
    int y = maze->mousePos.y;
    Direction dir = maze->mouseDir;

    // use bitwise OR operation to add the respective side walls from front, left, and right
    if (API::wallFront()) {
        maze->cellWalls[x][y] = maze->cellWalls[x][y] | dir_mask[dir];
        // updates the adjacenet cell with a direction mask
        if (dir == NORTH && y != 15)
            maze->cellWalls[x][y + 1] = maze->cellWalls[x][y + 1] | dir_mask[backwardStep(dir)];      
        else if (dir == EAST && x != 15)
            maze->cellWalls[x + 1][y] = maze->cellWalls[x + 1][y] | dir_mask[backwardStep(dir)];      
        else if (dir == SOUTH && y != 0)
            maze->cellWalls[x][y - 1] = maze->cellWalls[x][y - 1] | dir_mask[backwardStep(dir)];           
        else if (dir == WEST && x != 0)
            maze->cellWalls[x - 1][y] = maze->cellWalls[x - 1][y] | dir_mask[backwardStep(dir)];
    }
        
    
    if (API::wallLeft()) {
        maze->cellWalls[x][y] = maze->cellWalls[x][y] | dir_mask[counterClockwiseStep(dir)];
        // updates the adjacenet cell with a direction mask
        if (dir == NORTH && x != 0)
            maze->cellWalls[x - 1][y] = maze->cellWalls[x - 1][y] | dir_mask[clockwiseStep(dir)];
        else if (dir == EAST && y != 15)
            maze->cellWalls[x][y + 1] = maze->cellWalls[x][y + 1] | dir_mask[clockwiseStep(dir)];
        else if (dir == SOUTH && x != 15)
            maze->cellWalls[x + 1][y] = maze->cellWalls[x + 1][y] | dir_mask[clockwiseStep(dir)];
        else if (dir == WEST && y != 0)
            maze->cellWalls[x][y - 1] = maze->cellWalls[x][y - 1] | dir_mask[clockwiseStep(dir)];
    }
        
        
    if (API::wallRight()) {
        maze->cellWalls[x][y] = maze->cellWalls[x][y] | dir_mask[clockwiseStep(dir)];
        // updates the adjacenet cell with a direction mask
        if (dir == NORTH && x != 15)
            maze->cellWalls[x + 1][y] = maze->cellWalls[x + 1][y] | dir_mask[counterClockwiseStep(dir)];
        else if (dir == EAST && y != 0)
            maze->cellWalls[x][y - 1] = maze->cellWalls[x][y - 1] | dir_mask[counterClockwiseStep(dir)];
        else if (dir == SOUTH && x != 0)
            maze->cellWalls[x - 1][y] = maze->cellWalls[x - 1][y] | dir_mask[counterClockwiseStep(dir)];
        else if (dir == WEST && y != 15)
            maze->cellWalls[x][y + 1] = maze->cellWalls[x][y + 1] | dir_mask[counterClockwiseStep(dir)];
    }
}


void floodFill(Maze* maze, int goalSize) {
    // this is the floodfill algorithm that gets called to repeatedly update the cell distances in the maze
    // as new walls are discovered with each movement forward
    Queue visitedCells;
    int head = visitedCells.head;
    int tail = visitedCells.tail;

    for (int i = 0; i < MAZE_SIZE; ++i) {
        for (int j = 0; j < MAZE_SIZE; ++j)
            maze->distances[i][j] = MAX_COST;
    }

    // sets all the goal positions to a distance of 0 and adds it to the visitedCells queue
    for (int i = 0; i < goalSize; ++i) {
        maze->distances[maze->goalPos[i].x][maze->goalPos[i].y] = 0;
        visitedCells.array[tail] = {maze->goalPos[i].x, maze->goalPos[i].y};
        tail++;
    }

    // breadth first search that explores neighbor cells and adds it to the queue if they are not blocked and needs to update the distance cost
    int newCost;
    Coord cur_pos;
    CellList* neighbors;

    while (tail - head > 0) {
        cur_pos = visitedCells.array[head];
        head++;
        newCost = maze->distances[cur_pos.x][cur_pos.y] + 1;

        neighbors = getNeighborCells(maze, cur_pos);
        for (int i = 0; i < neighbors->size; ++i) {
            // "if neighbor cell is not blocked and the cell's distance value is greater than newCost"
            if (!neighbors->cells[i].blocked && (maze->distances[neighbors->cells[i].pos.x][neighbors->cells[i].pos.y] > newCost)) {
                maze->distances[neighbors->cells[i].pos.x][neighbors->cells[i].pos.y] = newCost;
                visitedCells.array[tail] = neighbors->cells[i].pos;
                tail++;
            }
        }
    }
}


Cell getBestCell(Maze* maze, Coord c) {
    // finds the best cell to move to from all the adjacent cells using getNeighborCells
    int min = maze->distances[maze->mousePos.x][maze->mousePos.y];
    CellList* neighbors = getNeighborCells(maze, c);
    Cell result;

    for (int i = 0; i < neighbors->size; i++) {
        // if statement to check for the lowest cell cost of a valid neighbor
        if (!neighbors->cells[i].blocked && maze->distances[neighbors->cells[i].pos.x][neighbors->cells[i].pos.y] < min) {
            min = maze->distances[neighbors->cells[i].pos.x][neighbors->cells[i].pos.y];
            result = neighbors->cells[i];
        }
    }

    return result;
}


void move(Maze* maze, Cell cell) {
    // updates the mouse direction to the best cell to move to and moves forward to the next cell
    if (clockwiseStep(maze->mouseDir) == cell.dir)
        turnRight();
    else if (counterClockwiseStep(maze->mouseDir) == cell.dir)
        turnLeft();
    else if (backwardStep(maze->mouseDir) == cell.dir)
        turnAround();

    maze->mouseDir = cell.dir;
    API::moveForward(1); 
}



int main(int argc, char* argv[]) {
    // initializing the maze struct object with goalPos and mousePos
    Maze maze;
    maze.mousePos = {0, 0};
    maze.mouseDir = NORTH;
    maze.goalPos = (Coord *)malloc(4 * sizeof(Coord));
    maze.goalPos[0] = {7, 7};
    maze.goalPos[1] = {8, 7};
    maze.goalPos[2] = {7, 8};
    maze.goalPos[3] = {8, 8};

    // initializes all walls to 0b0000 to and distances to max cost
    for (int i = 0; i < MAZE_SIZE; ++i) {
        for (int j = 0; j < MAZE_SIZE; ++j) {
            maze.cellWalls[i][j] = 0b0000;
            maze.distances[i][j] = MAX_COST;
        }
    }

    for (int j = 0; j < 4; j++)
        API::setColor(maze.goalPos[j].x, maze.goalPos[j].y, 'B');

    log("Running...");
    API::setColor(0, 0, 'G');
    API::setText(0, 0, "start");
    while (!isGoal(maze.mousePos, maze.goalPos, 4)) {

        // 1. scans the maze walls and updates the simulator
        scanWalls(&maze);

        // 2. updates all the distances with floodfill and updates simulator
        floodFill(&maze, 4);
        updateSimulator(maze);

        // 3. finds the best cell and moves in that direction
        Cell target = getBestCell(&maze, maze.mousePos);
        move(&maze, target);
        updateMousePos(&maze.mousePos, maze.mouseDir);
    }


    // once the mouse has got to the goal cell, it will run floodfill again to go back to the start
    // only this time, the goalPos is (0, 0)
    maze.goalPos[0] = {0, 0};
    log("Going back to the start...");
    while (!isGoal(maze.mousePos, maze.goalPos, 1)) {
        scanWalls(&maze);

        floodFill(&maze, 1);
        updateSimulator(maze);

        Cell target = getBestCell(&maze, maze.mousePos);
        move(&maze, target);
        updateMousePos(&maze.mousePos, maze.mouseDir);
        API::setColor(maze.mousePos.x, maze.mousePos.y, 'Y');
    }
}
