#pragma once

#include <tuple>
#include <vector>
#include <memory>
#include <cassert>
#include <limits>
#include <cmath>
#include <random>
#include <chrono>
#include <algorithm>

#include "Hex_Environement.h"



class IA_Player : public Player_Interface {
    char _player;
    unsigned int _taille;
    unsigned int _time_limit_ms = 2000; // Par défaut, 2 secondes par coup
public:
    IA_Player(char player, unsigned int taille=10) : _player(player), _taille(taille) {
        assert(player == 'X' || player == 'O');

    }

    void otherPlayerMove(int row, int col) override {
        // l'autre joueur à joué (row, col)
    }

    std::tuple<int, int> getMove(Hex_Environement& hex) override {
        int row, col; // TODO TP3 : choisir le coups row, col a jouer

        ///// Exemple d'un choix aléatoire ////////////
        do {
            row = rand()%_taille; 	// Choix aléatoire
            col = rand()%_taille; 	// Choix aléatoire
        } while( hex.isValidMove(row, col) == false );
        //////////////////////////////////////////////

        return {row, col};
    }

    void MCTS_TimeLimit(unsigned int time_limit_ms) {
        _time_limit_ms = time_limit_ms;
    }
};


