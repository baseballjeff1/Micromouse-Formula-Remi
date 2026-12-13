#include "floodfill.h"
#include "irSensor.h"
#include "motors.h"
#include "math.h"

// Properties of Mouse
//float x;
//float y;
//float vel;
//float theta;
//float omega;

// constants for maze direction characters and bit masks
const char dir_chars[4] = {'n', 'e', 's', 'w'};

const int dir_mask[4] = {0b1000, 0b0100, 0b0010, 0b0001};


int isGoal(Coord c, Coord goal[], int goalSize) {
    // checks if the current position is inside the goal
    for (int i = 0; i < goalSize; i++) {
        if ((c.x == goal[i].x) && (c.y == goal[i].y))
            return 1;
    }

    return 0;
}


void mazeInit(Maze* maze) {
	maze->mousePos.x = 0;
	maze->mousePos.y = 0;

	/* MOUSE DIRECTION */
	maze->mouseDir = NORTH;

	/* GOAL POSITION */
	maze->goalPos[0].x = 7;
	maze->goalPos[0].y = 7;

    maze->goalPos[1].x = 8;
    maze->goalPos[1].y = 7;

  	maze->goalPos[2].x = 7;
    maze->goalPos[2].y = 8;

    maze->goalPos[3].x = 8;
    maze->goalPos[3].y = 8;

    /* DISTANCES AND CELL WALLS INITIALIZATION */
	for (int i = 0; i < MAZE_SIZE; ++i) {
		for (int j = 0; j < MAZE_SIZE; ++j) {
			maze->cellWalls[i][j] = 0b0000;
			maze->distances[i][j] = MAX_COST;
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
    Direction result = (dir + 1) % 4;
    return result;
}

Direction counterClockwiseStep(Direction dir) {
    // updates the Direction with (cur_dir + 3) % 4 and rotates the mouse
    Direction result = (dir + 3) % 4;
    return result;
}

Direction backwardStep(Direction dir) {
    // updates the Direction with (cur_dir + 2) % 4 and rotates the mouse
    Direction result = (dir + 2) % 4;
    return result;
}


void getNeighborCells(Maze* maze, Coord* c, CellList* cellList) {
    // returns a dynamic array of Cell objects of the adjecent cells from Coord c
    // index is for the dynamic array index of Cell*
    // CellList* cellList = (CellList *)malloc(sizeof(CellList));
    int cx = c->x;
    int cy = c->y;
    Coord north = {cx, cy + 1};
    Coord east = {cx + 1, cy};
    Coord south = {cx, cy - 1};
    Coord west = {cx - 1, cy};

    // using if statements to find the number of adjacent cells in the Coord
    // checks for edges, corner, or middle cells
    int adjCells;
    if ((cx == 0 || cx == 15) && (cy == 0 || cy == 15)) // corner case
        adjCells = 2;
    else if (cx == 0 || cx == 15 || cy == 0 || cy == 15) // edge case
        adjCells = 3;
    else            // middle
        adjCells = 4;

    cellList->size = adjCells;
    // cellList->cells = (Cell *)malloc(adjCells * sizeof(Cell));

    // this will check if each adjacent cell side is valid, then add its Pos, Direction, and blocked
    // attributes to the Cell*, then increment the index by 1 to the next cell side
    int block;
    int index = 0;
    if (!((north.x <= -1 || north.x >= 16) && (north.y <= -1 || north.y >= 16))) {
        block = maze->cellWalls[cx][cy] & NORTH_MASK;
        cellList->cells[index].pos = north;
        cellList->cells[index].dir = NORTH;
        cellList->cells[index].blocked = block;
        index++;
    }

    if (!((east.x <= -1 || east.x >= 16) && (east.y <= -1 || east.y >= 16))) {
        block = maze->cellWalls[cx][cy] & EAST_MASK;
        cellList->cells[index].pos = east;
        cellList->cells[index].dir = EAST;
        cellList->cells[index].blocked = block;
        index++;
    }

    if (!((south.x <= -1 || south.x >= 16) && (south.y <= -1 || south.y >= 16))) {
        block = maze->cellWalls[cx][cy] & SOUTH_MASK;
        cellList->cells[index].pos = south;
        cellList->cells[index].dir = SOUTH;
        cellList->cells[index].blocked = block;
        index++;
    }

    if (!((west.x <= -1 || west.x >= 16) && (west.y <= -1 || west.y >= 16))) {
        block = maze->cellWalls[cx][cy] & WEST_MASK;
        cellList->cells[index].pos = west;
        cellList->cells[index].dir = WEST;
        cellList->cells[index].blocked = block;
    }

    // return cellList;
}


void scanWalls(Maze* maze) {
    // scans for all the walls surrounding Coord c and adds the info to the cellWalls array
    int x = maze->mousePos.x;
    int y = maze->mousePos.y;
    Direction dir = maze->mouseDir;

    int front = wallFront();
    int left = wallLeft();
    int right = wallRight();

    // use bitwise OR operation to add the respective side walls from front, left, and right
    // use bitwise OR operation to add the respective side walls from front, left, and right
    if (front) {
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


    if (left) {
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


    if (right) {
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

    maze->mouseDir %= 4;
}


void floodFill(Maze* maze, int goalSize) {
    // this is the floodfill algorithm that gets called to repeatedly update the cell distances in the maze
    // as new walls are discovered with each movement forward
    Queue visitedCells;
    visitedCells.head = 0;
    visitedCells.tail = 0;

    int head = visitedCells.head;
    int tail = visitedCells.tail;

    for (int i = 0; i < MAZE_SIZE; ++i) {
        for (int j = 0; j < MAZE_SIZE; ++j)
            maze->distances[i][j] = MAX_COST;
    }

    // sets all the goal positions to a distance of 0 and adds it to the visitedCells queue
    for (int i = 0; i < goalSize; ++i) {
        maze->distances[maze->goalPos[i].x][maze->goalPos[i].y] = 0;
        visitedCells.array[tail].x = maze->goalPos[i].x;
        visitedCells.array[tail].y = maze->goalPos[i].y;
        tail++;
    }

    // breadth first search that explores neighbor cells and adds it to the queue if they are not blocked and needs to update the distance cost
    int newCost;
    Coord cur_pos;
    // CellList* neighbors = (CellList*) malloc(sizeof(CellList));

    while (tail - head > 0) {
        cur_pos = visitedCells.array[head++];
        newCost = maze->distances[cur_pos.x][cur_pos.y] + 1;
        CellList neighbors;

        getNeighborCells(maze, &cur_pos, &neighbors);
        for (int i = 0; i < neighbors.size; ++i) {
            // "if neighbor cell is not blocked and the cell's distance value is greater than newCost"
            if (!neighbors.cells[i].blocked && (maze->distances[neighbors.cells[i].pos.x][neighbors.cells[i].pos.y] > newCost)) {
                maze->distances[neighbors.cells[i].pos.x][neighbors.cells[i].pos.y] = newCost;
                visitedCells.array[tail] = neighbors.cells[i].pos;
                tail++;
            }
        }
        //free(neighbors);
    }

    // free(neighbors->cells);

    //return maze;
}


Cell getBestCell(Maze* maze, Coord c) {
    // finds the best cell to move to from all the adjacent cells using getNeighborCells
    int min = maze->distances[maze->mousePos.x][maze->mousePos.y];
    CellList neighbors;
    getNeighborCells(maze, &c, &neighbors);
    Cell result;

    for (int i = 0; i < neighbors.size; i++) {
        // if statement to check for the lowest cell cost of a valid neighbor
        if (!neighbors.cells[i].blocked && maze->distances[neighbors.cells[i].pos.x][neighbors.cells[i].pos.y] < min) {
            min = maze->distances[neighbors.cells[i].pos.x][neighbors.cells[i].pos.y];
            result = neighbors.cells[i];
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

//    HAL_Delay(10);
//    if (maze->cellWalls[maze->mousePos.x][maze->mousePos.y] & dir_mask[backwardStep(maze->mouseDir)]) {
//    	// backing into the wall to reset physical position in the maze
//    	moveBackward(200, 200);
//        HAL_Delay(500);
//
//        motorReset();
//    	moveForwardX(0.04);
//    }
}




