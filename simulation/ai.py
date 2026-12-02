# Author: Alfredo Regla
# Course: CECS 490A/B - Senior Capstone Design
# Project: Reversi-ously Smart (Othello+)
# File: ai.py - Minimax AI with Alpha-Beta Pruning (depth-6)
#
# Board evaluation:
#   score = positional_weight[row][col] + 2 * (ai_moves - human_moves)
#
# Positional weight table:
#   Corners (+4), X-squares (-4), Edges (+2), C-squares (-3), Interior (0-1)

from constants import *
from game import *

POSITION_WEIGHTS = [
    [ 4, -3,  2,  1,  1,  2, -3,  4],
    [-3, -4, -1, -1, -1, -1, -4, -3],
    [ 2, -1,  1,  0,  0,  1, -1,  2],
    [ 1, -1,  0,  1,  1,  0, -1,  1],
    [ 1, -1,  0,  1,  1,  0, -1,  1],
    [ 2, -1,  1,  0,  0,  1, -1,  2],
    [-3, -4, -1, -1, -1, -1, -4, -3],
    [ 4, -3,  2,  1,  1,  2, -3,  4],
]

# Source code to be added
