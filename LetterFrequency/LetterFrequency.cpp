#include <iostream>
#include <string>
#include <vector>
#include "askiplot.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <sstream>
#include <fstream>

#define NOMINMAX
#include <Windows.h>

using namespace std;
const int LETTER_COUNT = 33;
const string letters = "абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
const string bigLetters = "АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";

vector<int> scaleColumns(const vector<int>& values, int maxLength)
{
    if (maxLength < 1 || maxLength > 80)
        throw invalid_argument("Недопустима довжина стовпчика.");
    vector<int> result;

    for (int value : values)
    {
        if (value < 0 || value > 1000000)
            throw invalid_argument("Недопустиме значення частоти.");
    }

    if (values.empty())
        return result;

    int maxValue = *max_element(values.begin(), values.end());

    // Якщо всі значення дорівнюють нулю
    if (maxValue == 0)
    {
        result.resize(values.size(), 0);
        return result;
    }

    // Масштабування довжин стовпчиків
    for (int value : values)
    {
        int length = round(
            (double)value / maxValue * maxLength
        );
        if (value > 0 && length == 0)
        {
            length = 1;
        }
        result.push_back(length);
    }

    return result;
}

void printDiagram(string letters, int count[], int threshold, ostream& out)
{
    int selectedCount = 0;
    vector<int> selectedValues;
    
    for (int i = 0; i < LETTER_COUNT; i++)
    {
        if (count[i] >= threshold)
        {
            selectedCount++;

            selectedValues.push_back(count[i]);
        }
    }

    if (selectedCount == 0)
    {
        out << "Немає літер із заданою частотою." << endl;
        return;
    }

    const int plotWidth = 80;
    const int maxBarHeight = 50;
    const int plotHeight = maxBarHeight + 2;
    vector<askiplot::Bar> bars;

    vector<int> scaledHeights = scaleColumns(selectedValues, maxBarHeight);

    int barIndex = 0;

    for (int i = 0; i < LETTER_COUNT; i++)
    {
        if (count[i] >= threshold)
        {
            int column = barIndex * plotWidth / selectedCount;
            int nextColumn = (barIndex + 1) * plotWidth / selectedCount;
            int slotWidth = nextColumn - column;

            int barWidth = plotWidth / selectedCount / 4;
            if (barWidth < 1) {
                barWidth = 1;
            }

            column += (slotWidth - barWidth) / 2;

            int barHeight = scaledHeights[barIndex];

            askiplot::Bar bar;
            bar.SetName(to_string(barIndex + 1));
            bar.SetColumn(column);
            bar.SetWidth(barWidth);
            bar.SetHeight(barHeight);
            bar.SetBrush(askiplot::Brush('#'));
            bar.SetEmpty(false);
            bars.push_back(bar);

            barIndex++;
        }
    }
    askiplot::BarPlot diagram(plotWidth, plotHeight);
    diagram.PlotBars(bars);
    diagram.DrawBarLabels(askiplot::Offset(0, 1));

    out << diagram.Serialize() << endl;

    out << "Кількість входжень:" << endl;

    int printed = 0;
    for (int i = 0; i < LETTER_COUNT; i++) {
        if (count[i] >= threshold) {
            printed++;
            out << printed << " - " << letters[i] << ": " << count[i] << "\t";

            if (printed % 6 == 0) {
                out << endl;
            }
        }
    }
    if (printed % 6 != 0) {
        out << endl;
    }
}
string process(const string& data)
{
    istringstream in(data);
    ostringstream out;
    string text;
    getline(in, text);
    int count[LETTER_COUNT] = { 0 };
    bool hasLetters = false;

    if (text.empty())
    {
        return "Помилка: немає тексту.";
    }
    for (int i = 0; i < text.length(); i++)
    {
        for (int j = 0; j < LETTER_COUNT; j++)
        {
            if (text[i] == letters[j] || text[i] == bigLetters[j])
            {
                count[j]++;
                hasLetters = true;
                break;
            }
        }
    }

    if (hasLetters == false)
    {
        return "Помилка: немає українських літер.";
    }
    string input;
    int threshold = 0;
    bool valid = true;
    in >> input;

    for (int i = 0; i < input.length(); i++)
    {
        if (input[i] < '0' || input[i] > '9')
        {
            valid = false;
            break;
        }
    }

    if (valid)
    {
        try
        {
            threshold = stoi(input);
        }
        catch (...)
        {
            valid = false;
        }
    }

    if (!valid || threshold < 1)
    {
        return "Помилка: введіть додатне ціле число.";
    }

    printDiagram(letters, count, threshold, out);

    return out.str();
}

string summarizeResult(const string& result)
{
    string heading = "Кількість входжень:";
    size_t pos = result.find(heading);

    // Якщо програма повернула повідомлення про помилку
    if (pos == string::npos)
        return result;

    vector<int> heights(80, 0);
    istringstream diagram(result.substr(0, pos));
    string line;

    // Підрахунок символів стовпчиків діаграми
    while (getline(diagram, line))
    {
        for (int i = 0; i < line.length() && i < 80; i++)
        {
            if (line[i] == '#')
                heights[i]++;
        }
    }

    ostringstream out;
    istringstream frequencies(result.substr(pos + heading.length()));

    int number, frequency;
    char dash, letter, colon;

    out << "Частоти:";

    while (frequencies >> number >> dash >> letter >> colon >> frequency)
    {
        out << " " << letter << "-" << frequency;
    }

    out << "; Висоти:";

    for (int i = 0; i < heights.size(); i++)
    {
        if (heights[i] > 0 && (i == 0 || heights[i - 1] == 0))
            out << " " << heights[i];
    }

    return out.str();
}

struct TestCase
{
    string input;      // що подаємо на вхід
    string expected;   // що очікуємо на виході
};

int runTests()
{
    vector<TestCase> cases = {
        { "", "Помилка: немає тексту." },

        { "а\n1", "Частоти: а-1; Висоти: 50" },

        { "123 456 !?\n1", "Помилка: немає українських літер." },

        { "Скоро настане зима\n1",
              "Частоти: а-3 е-1 з-1 и-1 к-1 м-1 н-2 о-2 р-1 с-2 т-1; "
              "Висоти: 50 17 17 17 17 17 33 33 17 33 17" },

        { "АаБб\n1", "Частоти: а-2 б-2; Висоти: 50 50" },

        { "   \n1", "Помилка: немає українських літер." }
    };

    int passed = 0;

    for (const TestCase& c : cases)
    {
        string actual = summarizeResult(process(c.input));
        bool ok = (actual == c.expected);

        if (ok) passed++;

        cout << (ok ? "ЗБІГ    " : "ПОМИЛКА ")
            << "вхід «" << c.input
            << "» очікується «" << c.expected
            << "» фактично «" << actual << "»" << endl;
    }

    cout << "Пройшло " << passed << " з " << cases.size()
        << endl;

    return static_cast<int>(cases.size()) - passed;
}

int main(int argc, char* argv[])
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    if (argc > 1 && string(argv[1]) == "--test")
        return runTests();

    string text;
    string input;
    string path;
    string choice;

    bool interactive = !(argc > 1 && string(argv[1]) == "--file");

    if (interactive)
    {
        cout << "Частотний аналіз українських літер" << endl;
        cout << endl;
        cout << "Оберіть спосіб введення тексту:" << endl;
        cout << "1. Введення з клавіатури" << endl;
        cout << "2. Зчитування з файлу" << endl;
        cout << "0. Вихід" << endl;
        cout << endl;
        cout << "Ваш вибір: ";
        getline(cin, choice);

        if (choice == "0")
            return 0;

        if (choice != "1" && choice != "2")
        {
            cout << "Помилка: неправильний вибір." << endl;
            cout << "Натисніть Enter для виходу.";
            cin.get();
            return 0;
        }
    }
    else
    {
        choice = "2";
    }

    // Введення тексту з клавіатури
    if (choice == "1")
    {
        cout << "Введіть текст для аналізу: ";
        getline(cin, text);
    }

    // Зчитування тексту з файлу
    if (choice == "2")
    {
        if (interactive)
        {
            cout << "Введіть шлях до файлу: ";
            getline(cin, path);

            // Видалення лапок зі шляху до файлу
            if (path.size() >= 2 && path.front() == '"' && path.back() == '"')
            {
                path = path.substr(1, path.size() - 2);
            }
        }
        else
        {
            if (argc < 3)
            {
                cout << "Помилка: не вказано шлях до файлу." << endl;
                return 0;
            }

            path = argv[2];
        }

        ifstream file(path);

        if (!file.is_open())
        {
            cout << "Помилка: не вдалося відкрити файл." << endl;

            if (interactive)
            {
                cout << "Натисніть Enter для виходу.";
                cin.get();
            }

            return 0;
        }

        string line;

        while (getline(file, line))
        {
            if (!text.empty())
                text += " ";

            text += line;
        }

        file.close();
    }

    // Запит порогового значення
    if (text.find_first_of(letters + bigLetters) != string::npos)
    {
        cout << "Введіть порогове значення: ";
        getline(cin, input);
        cout << endl;
    }

    cout << process(text + "\n" + input) << endl;

    // Очікування перед закриттям консолі
    if (interactive)
    {
        cout << "Натисніть Enter для виходу.";
        cin.get();
    }

    return 0;
}
