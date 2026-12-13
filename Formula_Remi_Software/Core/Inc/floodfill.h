/*
 * floodfill.h
 *
 *  Created on: Apr 28, 2025
 *      Author: jeffreyfrederick
 */
#include "main.h"

#ifndef INC_FLOODFILL_H_
#define INC_FLOODFILL_H_


// maze size and distance maximum values
#define QUEUE_MAX 256
#define MAZE_SIZE 16
#define MAX_COST 255


typedef struct { // data structure with 2 integer coordinates
    int x;
    int y;
} Coord;


typedef enum { // direction structure
	NORTH = 0,
	EAST = 1,
	SOUTH = 2,
	WEST = 3
} Direction;

typedef enum { // direction bit mask
    NORTH_MASK = 0b1000,
    EAST_MASK  = 0b0100,
    SOUTH_MASK = 0b0010,
    WEST_MASK  = 0b0001
} DirectionBitmask;

typedef struct { // struct for each cell
    Coord pos;
    Direction dir;
    int blocked;
} Cell;

typedef struct { // main maze data structure
	Coord mousePos;
	Direction mouseDir;
	int distances[MAZE_SIZE][MAZE_SIZE];
	int cellWalls[MAZE_SIZE][MAZE_SIZE];
	Coord goalPos[4];
} Maze;

typedef struct { // for neighbor cells stored in array
    int size;
    Cell cells[4];
} CellList;

typedef struct { // queue for floodfill
    Coord array[QUEUE_MAX];
    int head;
    int tail;
} Queue;


int isGoal(Coord c, Coord* goal, int goalSize);

void updateMousePos(Coord* pos, Direction dir);

void mazeInit(Maze* maze);


Direction clockwiseStep(Direction dir);

Direction counterClockwiseStep(Direction dir);

Direction backwardStep(Direction dir);


//CellList* getNeighborCells(Maze* maze, Coord* c);
void getNeighborCells(Maze* maze, Coord* c, CellList*);

void scanWalls(Maze* maze);

void floodFill(Maze* maze, int goalSize);

void checkWalls(void);


Cell getBestCell(Maze* maze, Coord c);

void move(Maze* maze, Cell cell);

void updateState(void);


#endif /* INC_FLOODFILL_H_ */
