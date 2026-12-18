// CIS 7 Course Project Part 2 - Case 4: Casino Blackjack
// This program uses one standard 52-card deck.
// The probability shown is the exact probability of winning IF the player
// stands with the current hand, using the cards that are still unknown.

#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <random>
#include <string>
#include <iomanip>
#include <cctype>

using namespace std;

struct Card {
    int rank;       // 1 = Ace, 2-10 = number cards, 11 = Jack, 12 = Queen, 13 = King
    string suit;
};

const string SUITS[4] = {"Hearts", "Diamonds", "Clubs", "Spades"};

string rankName(int rank) {
    if (rank == 1) return "Ace";
    if (rank == 11) return "Jack";
    if (rank == 12) return "Queen";
    if (rank == 13) return "King";
    return to_string(rank);
}

string cardName(const Card& card) {
    return rankName(card.rank) + " of " + card.suit;
}

int cardValue(int rank) {
    if (rank == 1) return 11;
    if (rank >= 10) return 10;
    return rank;
}

void addCardValue(int rank, int& total, int& softAces) {
    total += cardValue(rank);
    if (rank == 1) softAces++;

    // Change an Ace from 11 to 1 when the hand would otherwise bust.
    while (total > 21 && softAces > 0) {
        total -= 10;
        softAces--;
    }
}

int handTotal(const vector<Card>& hand) {
    int total = 0;
    int softAces = 0;
    for (const Card& card : hand) {
        addCardValue(card.rank, total, softAces);
    }
    return total;
}

bool isNaturalBlackjack(const vector<Card>& hand) {
    return hand.size() == 2 && handTotal(hand) == 21;
}

void showHand(const vector<Card>& hand) {
    for (const Card& card : hand) {
        cout << "  " << cardName(card) << '\n';
    }
    cout << "  Total: " << handTotal(hand) << '\n';
}

vector<Card> makeDeck() {
    vector<Card> deck;
    for (const string& suit : SUITS) {
        for (int rank = 1; rank <= 13; rank++) {
            deck.push_back({rank, suit});
        }
    }
    return deck;
}

Card drawCard(const vector<Card>& deck, size_t& nextCard) {
    Card drawn = deck.at(nextCard);
    nextCard++;
    return drawn;
}

// Counts of each rank among the cards that are unknown to the player.
// The dealer's hidden card is intentionally included as an unknown card.
array<int, 14> getUnknownCounts(const vector<Card>& playerHand, int dealerUpRank) {
    array<int, 14> counts{};
    for (int rank = 1; rank <= 13; rank++) counts[rank] = 4;

    for (const Card& card : playerHand) counts[card.rank]--;
    counts[dealerUpRank]--;

    return counts;
}

double finishProbability(int dealerTotal, int playerTotal,
                         bool playerNatural, bool dealerNatural) {
    bool dealerBust = dealerTotal > 21;

    if (playerNatural) {
        // A natural blackjack beats a dealer 21 made with three or more cards.
        if (dealerNatural) return 0.0; // A push is not counted as a win.
        return 1.0;
    }

    if (dealerNatural) return 0.0;
    if (dealerBust) return 1.0;
    if (playerTotal > dealerTotal) return 1.0;
    return 0.0; // A loss or a push is not counted as a win.
}

// Recursively explores every possible dealer draw by rank.
// Each branch is weighted by the number of cards of that rank still available.
double dealerDrawProbability(array<int, 14>& counts, int dealerTotal,
                             int dealerSoftAces, int cardsInDealerHand,
                             int playerTotal, bool playerNatural,
                             bool dealerNatural) {
    if (dealerTotal > 21) {
        return finishProbability(dealerTotal, playerTotal,
                                 playerNatural, dealerNatural);
    }

    if (cardsInDealerHand >= 2 && dealerTotal >= 17) {
        return finishProbability(dealerTotal, playerTotal,
                                 playerNatural, dealerNatural);
    }

    int cardsLeft = 0;
    for (int rank = 1; rank <= 13; rank++) cardsLeft += counts[rank];
    if (cardsLeft == 0) {
        return finishProbability(dealerTotal, playerTotal,
                                 playerNatural, dealerNatural);
    }

    double result = 0.0;
    for (int rank = 1; rank <= 13; rank++) {
        if (counts[rank] == 0) continue;

        double chance = static_cast<double>(counts[rank]) / cardsLeft;
        counts[rank]--;

        int newTotal = dealerTotal;
        int newSoftAces = dealerSoftAces;
        addCardValue(rank, newTotal, newSoftAces);

        bool newDealerNatural = dealerNatural;
        if (cardsInDealerHand == 1 && newTotal == 21) {
            newDealerNatural = true;
        }

        result += chance * dealerDrawProbability(
            counts, newTotal, newSoftAces, cardsInDealerHand + 1,
            playerTotal, playerNatural, newDealerNatural
        );

        counts[rank]++;
    }
    return result;
}

// Calculates the probability of winning if the player stands now.
// The first unknown dealer card is the dealer's hidden card.
double probabilityOfWinningIfStand(const vector<Card>& playerHand,
                                   int dealerUpRank) {
    int playerTotal = handTotal(playerHand);
    if (playerTotal > 21) return 0.0;

    bool playerNatural = isNaturalBlackjack(playerHand);
    array<int, 14> counts = getUnknownCounts(playerHand, dealerUpRank);

    int upTotal = 0;
    int upSoftAces = 0;
    addCardValue(dealerUpRank, upTotal, upSoftAces);

    int cardsLeft = 0;
    for (int rank = 1; rank <= 13; rank++) cardsLeft += counts[rank];
    if (cardsLeft == 0) return 0.0;

    double result = 0.0;
    for (int rank = 1; rank <= 13; rank++) {
        if (counts[rank] == 0) continue;

        double chance = static_cast<double>(counts[rank]) / cardsLeft;
        counts[rank]--;

        int dealerTotal = upTotal;
        int dealerSoftAces = upSoftAces;
        addCardValue(rank, dealerTotal, dealerSoftAces);

        bool dealerNatural = (dealerTotal == 21);
        result += chance * dealerDrawProbability(
            counts, dealerTotal, dealerSoftAces, 2,
            playerTotal, playerNatural, dealerNatural
        );

        counts[rank]++;
    }
    return result;
}

void printProbability(const vector<Card>& playerHand, int dealerUpRank) {
    double probability = probabilityOfWinningIfStand(playerHand, dealerUpRank);
    cout << fixed << setprecision(2);
    cout << "Chance of winning if you stand now: "
         << probability * 100.0 << "%\n";
}

void dealerPlay(vector<Card>& dealerHand, const vector<Card>& deck,
                size_t& nextCard) {
    while (handTotal(dealerHand) < 17 && nextCard < deck.size()) {
        dealerHand.push_back(drawCard(deck, nextCard));
    }
}

int main() {
    vector<Card> deck = makeDeck();

    random_device rd;
    mt19937 generator(rd());
    shuffle(deck.begin(), deck.end(), generator);

    size_t nextCard = 0;
    vector<Card> playerHand;
    vector<Card> dealerHand;

    // Deal in alternating order: player, dealer up card, player, dealer hole card.
    playerHand.push_back(drawCard(deck, nextCard));
    dealerHand.push_back(drawCard(deck, nextCard));
    playerHand.push_back(drawCard(deck, nextCard));
    dealerHand.push_back(drawCard(deck, nextCard));

    int dealerUpRank = dealerHand[0].rank;

    cout << "====================================\n";
    cout << "          CASINO BLACKJACK\n";
    cout << "====================================\n\n";

    cout << "Your hand:\n";
    showHand(playerHand);

    cout << "\nDealer's visible card: " << cardName(dealerHand[0]) << "\n";
    cout << "Dealer's second card is hidden.\n\n";

    if (isNaturalBlackjack(playerHand)) {
        cout << "You have a natural Blackjack!\n";
        cout << "Your chance of winning if you stand now:\n";
        printProbability(playerHand, dealerUpRank);
    } else {
        bool playerTurn = true;

        while (playerTurn && handTotal(playerHand) < 21) {
            printProbability(playerHand, dealerUpRank);

            cout << "\nChoose an action: (H)it or (S)tand: ";
            char choice;
            cin >> choice;
            choice = static_cast<char>(toupper(static_cast<unsigned char>(choice)));

            if (choice == 'H') {
                playerHand.push_back(drawCard(deck, nextCard));
                cout << "\nYou drew: " << cardName(playerHand.back()) << "\n";
                cout << "Your updated hand:\n";
                showHand(playerHand);

                cout << "\n";
                printProbability(playerHand, dealerUpRank);

                if (handTotal(playerHand) > 21) {
                    cout << "\nYou busted. You lose.\n";
                    playerTurn = false;
                } else if (handTotal(playerHand) == 21) {
                    cout << "\nYou have 21 and must stand.\n";
                    playerTurn = false;
                }
            } else if (choice == 'S') {
                playerTurn = false;
            } else {
                cout << "Please enter H or S.\n";
            }
        }
    }

    cout << "\nDealer reveals the hidden card: "
         << cardName(dealerHand[1]) << "\n";

    if (handTotal(playerHand) <= 21 &&
        (!isNaturalBlackjack(playerHand) || !isNaturalBlackjack(dealerHand))) {
        dealerPlay(dealerHand, deck, nextCard);
    }

    cout << "\nFinal player hand:\n";
    showHand(playerHand);
    cout << "\nFinal dealer hand:\n";
    showHand(dealerHand);

    int playerTotal = handTotal(playerHand);
        int dealerTotal = handTotal(dealerHand);
        bool playerNatural = isNaturalBlackjack(playerHand);
        bool dealerNatural = isNaturalBlackjack(dealerHand);

    cout << "\nResult: ";
    if (playerTotal > 21) {
        cout << "Player busted and loses.\n";
    } else if (playerNatural && dealerNatural) {
            cout << "Push. Both have a natural Blackjack.\n";
    } else if (playerNatural) {
        cout << "Player wins with a natural Blackjack!\n";
    } else if (dealerNatural) {
        cout << "Dealer wins with a natural Blackjack.\n";
    } else if (dealerTotal > 21) {
        cout << "Dealer busted. Player wins!\n";
    } else if (playerTotal > dealerTotal) {
        cout << "Player wins!\n";
    } else if (playerTotal < dealerTotal) {
        cout << "Dealer wins.\n";
    } else {
        cout << "Push. The hand is a tie.\n";
    }

    cout << "\nThanks for playing!\n";
    return 0;
}
