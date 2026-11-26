#include "algorithm.hpp"
#include <bitset>
#include <vector>
#include <unordered_set>
#include <cmath>
#include "Point.hpp"

using namespace std;

// Показатель связности
#define C(p) ( \
    (!p[1] && (p[2] || p[3])) + \
    (!p[3] && (p[4] || p[5])) + \
    (!p[5] && (p[6] || p[7])) + \
    (!p[7] && (p[0] || p[1]))   \
)

// Показатель концевых точек
#define N(p) min ( \
    (p[0] || p[1]) + (p[2] || p[3]) + (p[4] || p[5]) + (p[6] || p[7]), \
    (p[1] || p[2]) + (p[3] || p[4]) + (p[5] || p[6]) + (p[7] || p[0])  \
)

// Один раз генерирует таблицу на этапе компиляции на основе которой реализован алгоритм скелетизации.щсуф
constexpr bitset<512> generate_tab() {
    bitset<512> tab;
    bitset<8> cur;

    for (short i = 0; i < 256; ++i, cur = i) {
        short cur_N = N(cur);
        if (C(cur) == 1 && 2 <= cur_N && cur_N <= 3) {
            if (((cur[1] || cur[2] || !cur[4]) && cur[3]) == 0) tab[i*2] = true;
            if (((cur[5] || cur[6] || !cur[0]) && cur[7]) == 0) tab[i*2+1] = true;
        }
    }

    return tab;
}

constexpr bitset<512> tab = generate_tab();
const short a[8][2] = {{-1, -1}, {-1, 0}, {-1, 1}, {0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}};

// Возвращает true если данный пиксель имеет хоть один пиксель фона в окрестности
bool is_board(const vector<vector<bool>>& matrix, const int& line, const int& column) {
    for (short i = 0; i < 8; ++i) {
        if (!matrix[line + a[i][0]][column + a[i][1]]) return true;
    }
    return false;
}

// Преобразует окресность пикселя в индекс шаблона для tab
short pixel_to_index(const vector<vector<bool>>& matrix, const int& line, const int& column) {
    short index = 0;
    for (short i = 0; i < 8; ++i) {
        index += matrix[line + a[i][0]][column + a[i][1]] * pow(2, i);
    }
    return index;
}

/*
Принимает на вход матрицу где 1 - пиксель объекта, 0 - пиксель фона.
Границы входной матрицы должны быть фоном.
*/
void skeletonization(vector<vector<bool>>& matrix) {
    unsigned int height = matrix.size();
    unsigned int width = matrix[0].size();
    unordered_set<Point, PointHash> boarder;
    unordered_set<Point, PointHash> nextBoarder;

    // Первый раз ищем границы
    for (unsigned int line = 1; line < height - 1; line++) for (unsigned int column = 1; column < width - 1; column++) {
        if (matrix[line][column] && is_board(matrix, line, column)) {
            boarder.emplace(line, column);
        }
    }

    // even == true на четных и false на не четных итерациях
    bool even = false;
    // flag используется для отслеживания последней итерации
    bool flag = true;
    while (flag) {
        if (!even) flag = false;
        // Проходимся по границам
        for (auto it = boarder.begin(); it != boarder.end(); ) {
            Point i = *it;
            // Если шаблону соответствует true в tab (even == 1 на четных и 0 на не четных итерациях)
            if (tab[pixel_to_index(matrix, i.x, i.y) * 2 + even]) {
                // То оставляем этот пиксель в boarder, а всех его соседей едениц помещаем в nextBoarder
                for (short j = 0; j < 8; ++j) {
                    if (matrix[i.x + a[j][0]][i.y + a[j][1]]) {
                        nextBoarder.emplace(i.x + a[j][0], i.y + a[j][1]);
                    }
                }
                it++;
            // Иначе добавляем в nextBoarder сам пиксель и удаляем его из boarder
            } else {
                nextBoarder.emplace(i);
                it = boarder.erase(it);
            }
        }
        // Если на удаление осталась хотя бы одна точка то итерация не последняя
        if (!boarder.empty()) flag = true;
        if (even && !flag) break;

        // Удаляем из matrix все точки оставшиеся в boarder
        for (Point i : boarder) {
            matrix[i.x][i.y] = 0;
        }
        swap(boarder, nextBoarder);
        nextBoarder.clear();
        
        even = !even;
    }
}
