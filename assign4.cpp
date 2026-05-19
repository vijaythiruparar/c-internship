#include <iostream>
using namespace std;

char board[3][3];

void resetBoard() {
    char num = '1';

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            board[i][j] = num++;
        }
    }
}

void displayBoard() {
    cout << "\n";
    cout << " " << board[0][0] << " | " << board[0][1] << " | " << board[0][2] << endl;
    cout << "---|---|---\n";
    cout << " " << board[1][0] << " | " << board[1][1] << " | " << board[1][2] << endl;
    cout << "---|---|---\n";
    cout << " " << board[2][0] << " | " << board[2][1] << " | " << board[2][2] << endl;
}

bool checkWin(char player) {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == player && board[i][1] == player && board[i][2] == player)
            return true;

        if (board[0][i] == player && board[1][i] == player && board[2][i] == player)
            return true;
    }

    if (board[0][0] == player && board[1][1] == player && board[2][2] == player)
        return true;

    if (board[0][2] == player && board[1][1] == player && board[2][0] == player)
        return true;

    return false;
}

bool makeMove(char player, int choice) {
    int row = (choice - 1) / 3;
    int col = (choice - 1) % 3;

    if (choice < 1 || choice > 9) {
        cout << "Invalid move! Choose 1 to 9.\n";
        return false;
    }

    if (board[row][col] == 'X' || board[row][col] == 'O') {
        cout << "Position already taken!\n";
        return false;
    }

    board[row][col] = player;
    return true;
}

int main() {
    char replay;

    do {
        resetBoard();

        char currentPlayer = 'X';
        int choice;
        bool gameWon = false;

        cout << "\n===== Tic-Tac-Toe Game =====\n";
        cout << "Player 1: X\n";
        cout << "Player 2: O\n";

        for (int turn = 1; turn <= 9; turn++) {
            displayBoard();

            cout << "\nPlayer " << currentPlayer << ", enter your move: ";
            cin >> choice;

            if (!makeMove(currentPlayer, choice)) {
                turn--;
                continue;
            }

            if (checkWin(currentPlayer)) {
                displayBoard();
                cout << "\nPlayer " << currentPlayer << " wins!\n";
                gameWon = true;
                break;
            }

            currentPlayer = (currentPlayer == 'X') ? 'O' : 'X';
        }

        if (!gameWon) {
            displayBoard();
            cout << "\nGame Draw!\n";
        }

        cout << "\nDo you want to play again? (y/n): ";
        cin >> replay;

    } while (replay == 'y' || replay == 'Y');

    cout << "Thanks for playing!\n";

    return 0;
}