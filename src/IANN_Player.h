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
#include <numeric>


#include "HexCNN.h"
#include "Hex_Environement.h"


/**
 * Structure Union-Find
 */
struct IANN_UnionFind {
    std::vector<int> parent;
    std::vector<int> rang;

    IANN_UnionFind() = default;

    /**
     * @param nb_elements Nombre total d'éléments.
     */
    IANN_UnionFind(int nb_elements) : parent(nb_elements), rang(nb_elements, 0) {
        std::iota(parent.begin(), parent.end(), 0);
    }

    /**
     * Trouve le représentant de l'élément x avec path splitting.
     * @param x Élément à chercher.
     * @return  Racine de l'ensemble contenant x.
     */
    int trouver(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    /**
     * Fusionne les ensembles contenant a et b.
     * @param a Premier élément.
     * @param b Deuxième élément.
     */
    void unir(int a, int b) {
        int ra = trouver(a);
        int rb = trouver(b);
        if (ra == rb) return;
        if (rang[ra] < rang[rb]) std::swap(ra, rb);
        parent[rb] = ra;
        if (rang[ra] == rang[rb]) rang[ra]++;
    }

    /**
     * Vérifie si deux éléments sont dans le même ensemble.
     * @param a Premier élément.
     * @param b Deuxième élément.
     * @return  true si a et b sont connectés.
     */
    bool connectes(int a, int b) {
        return trouver(a) == trouver(b);
    }
};


/**
 * Plateau de simulation.
 * Utilise deux Union-Find (un par joueur) et des noeuds virtuels
 * de bord pour détecter la victoire par connexion bord-à-bord.
 */
struct IANN_PlateauSimulation {
    int taille = 0;
    std::vector<char> cases;
    IANN_UnionFind uf_x;
    IANN_UnionFind uf_o;
    char joueur_courant = 'X';

    static constexpr int DELTA_LIGNE[6]   = {-1, -1,  0, 0,  1, 1};
    static constexpr int DELTA_COLONNE[6] = { 0,  1, -1, 1, -1, 0};

    /**
     * Convertit (ligne, colonne) en index linéaire.
     */
    int versIndex(int ligne, int colonne) const {
        return ligne * taille + colonne;
    }

    /** Index du noeud virtuel du premier bord. */
    int indexBordA() const { return taille * taille; }

    /** Index du noeud virtuel du deuxième bord. */
    int indexBordB() const { return taille * taille + 1; }

    /**
     * Copie l'état du jeu  dans simulation.
     * @param hex    Environnement Hex source.
     * @param joueur Joueur dont c'est le tour ('X' ou 'O').
     */
    void copierDepuis(const Hex_Environement& hex, char joueur) {
        taille = hex.getSize();
        int nb_cases = taille * taille;
        cases.resize(nb_cases);
        uf_x = IANN_UnionFind(nb_cases + 2);
        uf_o = IANN_UnionFind(nb_cases + 2);
        joueur_courant = joueur;

        for (int ligne = 0; ligne < taille; ligne++) {
            for (int colonne = 0; colonne < taille; colonne++) {
                char contenu = hex.get(ligne, colonne);
                cases[versIndex(ligne, colonne)] = contenu;
                if (contenu != '-')
                    connecterCase(ligne, colonne, contenu);
            }
        }
    }

    /**
     * Rattache une case aux bords et fusionne avec ses voisins de même couleur.
     * @param ligne   Ligne de la case.
     * @param colonne Colonne de la case.
     * @param joueur  Propriétaire ('X' ou 'O').
     */
    void connecterCase(int ligne, int colonne, char joueur) {
        int index_case = versIndex(ligne, colonne);
        auto& uf = (joueur == 'X') ? uf_x : uf_o;

        if (joueur == 'X') {
            if (colonne == 0)          uf.unir(index_case, indexBordA());
            if (colonne == taille - 1) uf.unir(index_case, indexBordB());
        } else {
            if (ligne == 0)            uf.unir(index_case, indexBordA());
            if (ligne == taille - 1)   uf.unir(index_case, indexBordB());
        }

        for (int direction = 0; direction < 6; direction++) {
            int voisin_ligne   = ligne   + DELTA_LIGNE[direction];
            int voisin_colonne = colonne + DELTA_COLONNE[direction];

            if (voisin_ligne >= 0 && voisin_ligne < taille &&
                voisin_colonne >= 0 && voisin_colonne < taille &&
                cases[versIndex(voisin_ligne, voisin_colonne)] == joueur) {
                uf.unir(index_case, versIndex(voisin_ligne, voisin_colonne));
            }
        }
    }

    /**
     * Place un pion, connecte, vérifie la victoire et passe au joueur suivant.
     * @param ligne   Ligne cible.
     * @param colonne Colonne cible.
     * @return 'X'/'O' si victoire, '-' sinon.
     */
    char placerPion(int ligne, int colonne) {
        char joueur = joueur_courant;
        cases[versIndex(ligne, colonne)] = joueur;
        connecterCase(ligne, colonne, joueur);

        auto& uf = (joueur == 'X') ? uf_x : uf_o;
        bool victoire = uf.connectes(indexBordA(), indexBordB());
        joueur_courant = (joueur == 'X') ? 'O' : 'X';
        return victoire ? joueur : '-';
    }

    /**
     * Variante de placerPion acceptant un index linéaire.
     * @param index Index = ligne * taille + colonne.
     * @return 'X'/'O' si victoire, '-' sinon.
     */
    char placerPionParIndex(int index) {
        return placerPion(index / taille, index % taille);
    }

    /**
     * Vérifie si le joueur a connecté ses deux bords.
     * @param joueur 'X' ou 'O'.
     * @return true si le joueur a gagné.
     */
    bool aGagne(char joueur) {
        auto& uf = (joueur == 'X') ? uf_x : uf_o;
        return uf.connectes(indexBordA(), indexBordB());
    }
};


/**
 * Noeud de l'arbre MCTS utilisant PUCT.
 */
struct NoeudPUCT {
    int coup_ligne;
    int coup_colonne;
    char joue_par;

    float valeur_totale = 0.0f;
    int nb_visites = 0;
    float probabilite_a_priori;

    NoeudPUCT* noeud_parent;
    std::vector<NoeudPUCT*> enfants;
    bool est_developpe = false;

    /**
     * @param ligne   Ligne du coup .
     * @param colonne Colonne du coup.
     * @param joueur  Joueur ayant joué ce coup.
     * @param prior   Probabilité du CNN pour ce coup.
     * @param parent  Pointeur vers le noeud parent.
     */
    NoeudPUCT(int ligne, int colonne, char joueur, float prior, NoeudPUCT* parent)
        : coup_ligne(ligne), coup_colonne(colonne), joue_par(joueur),
          probabilite_a_priori(prior), noeud_parent(parent) {}

    /** Libère récursivement tous les noeuds enfants. */
    ~NoeudPUCT() {
        for (NoeudPUCT* enfant : enfants)
            delete enfant;
    }
};


class IANN_Player : public Player_Interface {
    HexCNN _net;
    char _player;
    unsigned int _taille;
    unsigned int _time_limit_ms = 2000; // Par défaut, 2 secondes par coup

    float _C_puct;

    std::mt19937 _rng;

    bool _utiliser_tete_valeur = true;
    bool _collecte_active = false;
    std::vector<TrainingExample>* _donnees_entrainement = nullptr;

    std::vector<float> get_dirichlet_noise(int taille_tableau, float alpha = 0.3f ) {
        // Génération du bruit de Dirichlet via des lois Gamma
        std::gamma_distribution<float> gamma(alpha, 1.0f);
        std::vector<float> noise(taille_tableau);
        float sum = 0.0f;
        for (size_t k = 0; k < noise.size(); ++k) {
            noise[k] = gamma(_rng);
            sum += noise[k];
        }
        
        // Normalisation pour que la somme soit égale à 1
        for (size_t k = 0; k < noise.size(); ++k) {
            noise[k] /= sum;
        }

        return noise;
    }
public:
    
    // Le constructeur par défaut avec HexCNN en paramètre
    IANN_Player(const HexCNN& net, char player, unsigned int taille=10, float Cpuct=2.5f) 
        : _net(net), _player(player), _taille(taille), _C_puct(Cpuct), _rng(std::random_device{}()) {
        assert(player == 'X' || player == 'O');
    }


    void otherPlayerMove(int row, int col) override {
        // l'autre joueur à joué (row, col)
    }

    /**
     * Détermine le meilleur coup à jouer en utilisant MCTS avec la formule PUCT.
     * @param hex État actuel du jeu Hex.
     * @return    (ligne, colonne) du coup choisi.
     */
    std::tuple<int, int> getMove(Hex_Environement& hex) override {
        auto debut = std::chrono::steady_clock::now();
        auto limite_temps = std::chrono::milliseconds(_time_limit_ms);

        IANN_PlateauSimulation plateau_de_base;
        plateau_de_base.copierDepuis(hex, hex.getPlayer());

        std::vector<std::pair<int, int>> coups_legaux;
        for (int ligne = 0; ligne < (int)_taille; ligne++)
            for (int colonne = 0; colonne < (int)_taille; colonne++)
                if (hex.isValidMove(ligne, colonne))
                    coups_legaux.push_back({ligne, colonne});

        if (coups_legaux.size() == 1) {
            if (_collecte_active && _donnees_entrainement) {
                TrainingExample exemple;
                exemple.state = encodeBoardState(plateau_de_base.cases, _taille, _player).squeeze(0);
                std::vector<std::vector<int>> compteur_visites(_taille, std::vector<int>(_taille, 0));
                compteur_visites[coups_legaux[0].first][coups_legaux[0].second] = 1;
                exemple.policy = encodePolicy(compteur_visites, _taille, _player, 1.0f);
                exemple.value_target = 0.0f;
                exemple.player = _player;
                _donnees_entrainement->push_back(exemple);
            }
            return coups_legaux[0];
        }

        char adversaire = (_player == 'X') ? 'O' : 'X';
        NoeudPUCT* racine = new NoeudPUCT(-1, -1, adversaire, 0.0f, nullptr);

        float valeur_racine = developperNoeud(racine, plateau_de_base);

        if (_collecte_active && !racine->enfants.empty()) {
            float alpha = 0.1f * _taille * _taille;
            auto bruit = get_dirichlet_noise((int)racine->enfants.size(), alpha);
            float epsilon = 0.25f;
            for (size_t i = 0; i < racine->enfants.size(); i++)
                racine->enfants[i]->probabilite_a_priori =
                    (1.0f - epsilon) * racine->enfants[i]->probabilite_a_priori + epsilon * bruit[i];
        }

        retropropager(racine, valeur_racine, _player);

        int nb_iterations = 0;
        while (true) {
            IANN_PlateauSimulation plateau = plateau_de_base;
            NoeudPUCT* noeud = racine;

            bool partie_terminee = false;
            while (noeud->est_developpe && !noeud->enfants.empty()) {
                noeud = choisirMeilleurEnfant(noeud);
                char resultat = plateau.placerPion(noeud->coup_ligne, noeud->coup_colonne);
                if (resultat != '-') {
                    partie_terminee = true;
                    retropropager(noeud, 1.0f, resultat);
                    break;
                }
            }

            if (!partie_terminee && !noeud->est_developpe) {
                char joueur_au_trait = plateau.joueur_courant;
                float valeur = developperNoeud(noeud, plateau);

                if (!_utiliser_tete_valeur) {
                    IANN_PlateauSimulation plateau_rollout = plateau;
                    char gagnant = simulerPartieAleatoire(plateau_rollout);
                    valeur = (gagnant == joueur_au_trait) ? 1.0f : -1.0f;
                }

                retropropager(noeud, valeur, joueur_au_trait);
            }

            nb_iterations++;
            if ((nb_iterations & 3) == 0) {
                auto maintenant = std::chrono::steady_clock::now();
                auto temps_ecoule = std::chrono::duration_cast<std::chrono::milliseconds>(
                    maintenant - debut);
                if (temps_ecoule >= limite_temps)
                    break;
            }
        }

        int meilleure_ligne = -1;
        int meilleure_colonne = -1;

        if (_collecte_active) {
            std::vector<float> probabilites(racine->enfants.size());
            float total_visites = 0;
            for (NoeudPUCT* enfant : racine->enfants)
                total_visites += enfant->nb_visites;

            if (total_visites > 0) {
                for (size_t i = 0; i < racine->enfants.size(); i++)
                    probabilites[i] = (float)racine->enfants[i]->nb_visites / total_visites;
            } else {
                for (size_t i = 0; i < racine->enfants.size(); i++)
                    probabilites[i] = racine->enfants[i]->probabilite_a_priori;
            }

            std::discrete_distribution<int> distribution(probabilites.begin(), probabilites.end());
            int index_choisi = distribution(_rng);
            meilleure_ligne   = racine->enfants[index_choisi]->coup_ligne;
            meilleure_colonne = racine->enfants[index_choisi]->coup_colonne;
        } else {
            int meilleur_nb_visites = -1;
            for (NoeudPUCT* enfant : racine->enfants) {
                if (enfant->nb_visites > meilleur_nb_visites) {
                    meilleur_nb_visites = enfant->nb_visites;
                    meilleure_ligne   = enfant->coup_ligne;
                    meilleure_colonne = enfant->coup_colonne;
                }
            }
        }

        if (_collecte_active && _donnees_entrainement) {
            TrainingExample exemple;
            exemple.state = encodeBoardState(plateau_de_base.cases, _taille, _player).squeeze(0);

            float total_visites = 0;
            std::vector<std::vector<int>> compteur_visites(_taille, std::vector<int>(_taille, 0));
            for (NoeudPUCT* enfant : racine->enfants) {
                compteur_visites[enfant->coup_ligne][enfant->coup_colonne] = enfant->nb_visites;
                total_visites += enfant->nb_visites;
            }
            if (total_visites < 1.0f) total_visites = 1.0f;

            exemple.policy = encodePolicy(compteur_visites, _taille, _player, total_visites);
            exemple.value_target = 0.0f;
            exemple.player = _player;
            _donnees_entrainement->push_back(exemple);
        }

        delete racine;
        return {meilleure_ligne, meilleure_colonne};
    }

    void MCTS_TimeLimit(unsigned int time_limit_ms) {
        _time_limit_ms = time_limit_ms;
    }

    /**
     * Désactive la tête de valeur du CNN.
     * Le MCTS utilise des rollouts aléatoires à la place.
     */
    void unactivateValueHead() {
        _utiliser_tete_valeur = false;
    }

    /**
     * Active la collecte de données d'entraînement.
     * @param exemples Pointeur vers le stockage des exemples.
     */
    void enableDataCollection(std::vector<TrainingExample>* exemples) {
        _collecte_active = true;
        _donnees_entrainement = exemples;
    }

private:
    /**
     * Développe un noeud feuille en appelant le CNN pour obtenir
     * la distribution de politique et la valeur estimée.
     * Crée un noeud enfant pour chaque coup légal disponible.
     * @param noeud   Noeud à développer.
     * @param plateau État courant du plateau de simulation.
     * @return        Valeur estimée par le CNN pour la position courante.
     */
    float developperNoeud(NoeudPUCT* noeud, const IANN_PlateauSimulation& plateau) {
        char joueur_au_trait = plateau.joueur_courant;
        auto [politique, valeur] = evaluateState(_net, plateau.cases, plateau.taille, joueur_au_trait);

        for (int ligne = 0; ligne < plateau.taille; ligne++) {
            for (int colonne = 0; colonne < plateau.taille; colonne++) {
                if (plateau.cases[ligne * plateau.taille + colonne] == '-') {
                    float prob = politique[ligne * plateau.taille + colonne];
                    noeud->enfants.push_back(
                        new NoeudPUCT(ligne, colonne, joueur_au_trait, prob, noeud));
                }
            }
        }

        noeud->est_developpe = true;
        return valeur;
    }

    /**
     * Sélectionne le meilleur enfant selon la formule PUCT.
     * @param noeud_parent Noeud dont on évalue les enfants.
     * @return             Enfant avec le meilleur score PUCT.
     */
    NoeudPUCT* choisirMeilleurEnfant(NoeudPUCT* noeud_parent) {
        float meilleur_score = -std::numeric_limits<float>::infinity();
        NoeudPUCT* meilleur = nullptr;
        float racine_visites_parent = std::sqrt((float)noeud_parent->nb_visites);

        for (NoeudPUCT* enfant : noeud_parent->enfants) {
            float exploitation = (enfant->nb_visites > 0)
                ? enfant->valeur_totale / enfant->nb_visites
                : 0.0f;

            float exploration = _C_puct * enfant->probabilite_a_priori
                * racine_visites_parent / (1.0f + enfant->nb_visites);

            float score = exploitation + exploration;
            if (score > meilleur_score) {
                meilleur_score = score;
                meilleur = enfant;
            }
        }
        return meilleur;
    }

    /**
     * Rétropropage la valeur estimée du noeud feuille jusqu'à la racine.
     * @param noeud          Noeud de départ de la rétropropagation.
     * @param valeur         Valeur à propager.
     * @param joueur_evalue  Joueur.
     */
    void retropropager(NoeudPUCT* noeud, float valeur, char joueur_evalue) {
        NoeudPUCT* courant = noeud;
        while (courant != nullptr) {
            courant->nb_visites++;
            if (courant->joue_par == joueur_evalue)
                courant->valeur_totale += valeur;
            else
                courant->valeur_totale -= valeur;
            courant = courant->noeud_parent;
        }
    }

    /**
     * Effectue une simulation aléatoire (rollout) jusqu'à la fin de la partie.
     *lorsque la tête de valeur du CNN est désactivée.
     * @param plateau Plateau de simulation (modifié sur place).
     * @return        'X' ou 'O' selon le gagnant de la simulation.
     */
    char simulerPartieAleatoire(IANN_PlateauSimulation& plateau) {
        if (plateau.aGagne('X')) return 'X';
        if (plateau.aGagne('O')) return 'O';

        std::vector<int> cases_vides;
        int nb_cases = plateau.taille * plateau.taille;
        for (int i = 0; i < nb_cases; i++)
            if (plateau.cases[i] == '-')
                cases_vides.push_back(i);

        for (int i = (int)cases_vides.size() - 1; i > 0; i--) {
            int j = _rng() % (i + 1);
            std::swap(cases_vides[i], cases_vides[j]);
        }

        for (int index_case : cases_vides) {
            char resultat = plateau.placerPionParIndex(index_case);
            if (resultat != '-') return resultat;
        }

        return plateau.aGagne('X') ? 'X' : 'O';
    }
};
