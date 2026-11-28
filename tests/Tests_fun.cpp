#include <string>
#include <vector>
#include <unordered_map>
#include <tuple>
#include "chess.hpp"
#include "config.hpp"
#include "algorithm.hpp"

std::string podmiana(std::string wej, char kolumna)
{
    std::string wyj ="";
    wyj+=wej.front();
    wej.erase(0,1);
    wyj+=kolumna;
    wyj+=wej;

    return wyj;
}

std::string podmiana(std::string wej, int rzad)
{
    std::string wyj ="";
    wyj+=wej.front();
    wej.erase(0,1);
    wyj+=std::to_string(rzad);
    wyj+=wej;

    return wyj;
}

std::vector<std::string> zamienNaNotacje(std::vector<moveS> druch, ChessGame gra)
{
    ChessGame zapas = gra;

    std::unordered_map<short, std::pair<short, short>> poleK;
    std::vector<std::string> wyj;

    for(int i=0; i<(int)druch.size(); ++i)
    {
        bool straznik = true;
        short str = -1;
        std::string pom = "";

        if(poleK.find((short)druch[i].trg_square + (short)druch[i].moved_piece*100) == poleK.end())
            poleK.insert(std::make_pair((short)druch[i].trg_square + (short)druch[i].moved_piece*100, std::make_pair((short)druch[i].src_square, i)));
        else
        {
            str = poleK[(short)druch[i].trg_square + (short)druch[i].moved_piece*100].first;
        }

        if(druch[i].castling)
        {
            if(druch[i].trg_square % 8 == 1)
                pom+="O-O";
            else
                pom+="O-O-O";

            straznik = false;
        }

        if(druch[i].promotion)
        {
            if(druch[i].capture)
            {
                pom+=(char)('a'+ -druch[i].src_square % 8 + 7);
                pom+="x";
                pom+=(char)('a'+ -druch[i].trg_square % 8 + 7);
                pom+=std::to_string(1 + (int)druch[i].trg_square / 8);
                pom+="=";
            }
            else
            {
                pom+=(char)('a'+ -druch[i].trg_square % 8 + 7);
                pom+=std::to_string(1 + (int)druch[i].trg_square / 8);
                pom+="=";
            }

            switch (druch[i].promotion_piece)
            {
            case ChessGame::Piece::pawn:
                pom+= "N";
                break;
            case ChessGame::Piece::bishop:
                pom+= "B";
                break;
            case ChessGame::Piece::rook:
                pom+= "R";
                break;
            case ChessGame::Piece::queen:
                pom+= "Q";
                break;
            default:
                break;
            }

            straznik = false;
        }

        if(straznik)
        {
            switch (druch[i].moved_piece)
            {
            case ChessGame::Piece::knight:
                pom+= "N";
                break;
            case ChessGame::Piece::bishop:
                pom+= "B";
                break;
            case ChessGame::Piece::rook:
                pom+= "R";
                break;
            case ChessGame::Piece::queen:
                pom+= "Q";
                break;
            case ChessGame::Piece::king:
                pom+= "K";
                break;
            default:
                break;
            }

            if(str + 1 && pom.size())
            {
                if((short)druch[i].src_square % 8 == str % 8)
                {
                    pom+=std::to_string(1 + (int)druch[i].src_square / 8);
                    short ind = (short)druch[i].trg_square + (short)druch[i].moved_piece*100;
                    wyj[poleK[ind].second] = podmiana(wyj[poleK[ind].second], 1 + poleK[ind].first / 8);
                }
                else
                {
                    pom+=(char)('a'+ -druch[i].src_square % 8 + 7);
                    short ind = (short)druch[i].trg_square + (short)druch[i].moved_piece*100;
                    wyj[poleK[ind].second] = podmiana(wyj[poleK[ind].second], (char)('a' - poleK[ind].first % 8 + 7));
                }
            }

            if(druch[i].capture)
            {
                if(druch[i].moved_piece == ChessGame::Piece::pawn)
                    pom+=(char)('a'+ -druch[i].src_square % 8 + 7);

                pom+="x";
            }

            pom+=(char)('a'+ -druch[i].trg_square % 8 + 7);
            pom+=std::to_string(1 + (int)druch[i].trg_square / 8);
        }

        zapas.makeMove(i);

        if(zapas.status() == ChessGame::Status::InProgress || zapas.status() == ChessGame::Status::Draw)
            pom+="#";
        else if(zapas.isCheck())
            pom+="+";

        zapas = gra;

        wyj.push_back(pom);
    }

    return wyj;
}

inline unsigned stouns(std::string const& value)
{
    unsigned result = 0;

    char const* p = value.c_str();
    char const* q = p + value.size();
    while (p < q)
    {
        result = (result << 1) + (result << 3) + *(p++) - '0';
    }
    return result;
}

bool PoprawnyRuch(ChessGame &gra, ChosenMove wej, std::vector<std::string> wyj)
{
    if(wej.notation.size() > 6)
        return false;


    if(wej.notation[0] > '0' && wej.notation[0] <= '9' && ((wej.notation[1] >= '0' && wej.notation[1] <= '9') || wej.notation.size() == 1))
    {
        auto pom = stouns(wej.notation);
        wej.index = pom-1;

        if(wej.index >= gra.possibleMoves().size())
            return false;

        gra.makeMove(wej.index);
        return true;
    }

    for(int i=0; i<(int)wyj.size(); ++i)
    {
        wyj[i].front() = toupper(wyj[i].front());
        wej.notation.front() = toupper(wej.notation.front());

        if(wyj[i].back() == '+' || wyj[i].back() == '#')
            wyj[i].resize(wyj[i].size()-1);

        if(wej.notation.back() == '+' || wej.notation.back() == '#')
            wej.notation.resize(wej.notation.size()-1);

        if(wej.notation == wyj[i])
        {
            wej.index = i;
            gra.makeMove(wej.index);
            return true;
        }
    }

    return false;
}
