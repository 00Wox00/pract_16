#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <Windows.h>
#include <conio.h>
#include <ctime>
using namespace std;
#define TICK 100
struct Bayum {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player {
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    long long totalDamage = 0;
    int alive = 1;
};

Bayum boss;
Player players[10];
int n;
int gameTime = 0;
int finished = 0;
int winner = 0;
int bossSpecialDamage = 0;
CRITICAL_SECTION cs;
HANDLE evStart;
HANDLE evRun;
HANDLE evStop;
HANDLE evHit[10];
HANDLE evSpecial[10];

int waitEvent(HANDLE e)
{
    HANDLE h[2];
    h[0] = evStop;
    h[1] = e;
    DWORD r = WaitForMultipleObjects(2, h, FALSE, INFINITE);
    if (r == WAIT_OBJECT_0)
        return 0;
    return 1;
}

void printTime()
{
    cout << "[" << gameTime << " мс] ";
}

int countAlive()
{
    int c = 0;
    for (int i = 0; i < n; i++)
    {
        if (players[i].alive == 1)
            c++;
    }
    return c;
}

void hitBoss(int id, int dmg, int special)
{
    int d = dmg * (100 - boss.resist) / 100;
    boss.health -= d;
    players[id].totalDamage += d;
    printTime();
    cout << players[id].name;
    if (special == 1)
        cout << " применяет спецатаку по Баюму, урон ";
    else
        cout << " атакует Баюма, урон ";
    cout << d << endl;
    if (boss.health <= 0)
    {
        boss.health = 0;
        finished = 1;
        winner = 1;
        printTime();
        cout << "Баюм погиб" << endl;
        SetEvent(evStop);
    }
}

void takeDamage(int id, int dmg)
{
    if (rand() % 100 < players[id].dodgeChance)
    {
        printTime();
        cout << players[id].name << " уклонился от атаки Баюма" << endl;
        return;
    }
    int d = dmg * (100 - players[id].defense) / 100;
    players[id].health -= d;
    printTime();
    cout << players[id].name << " получает урон " << d << endl;
    if (players[id].health <= 0)
    {
        players[id].health = 0;
        players[id].alive = 0;
        printTime();
        cout << players[id].name << " погиб" << endl;
        if (countAlive() == 0)
        {
            finished = 1;
            winner = 2;
            SetEvent(evStop);
        }
    }
}

DWORD WINAPI BossThread(LPVOID p)
{
    int attackTimer = 0;
    int specialTimer = 0;
    if (waitEvent(evStart) == 0)
        return 0;
    while (true)
    {
        if (waitEvent(evRun) == 0)
            return 0;
        Sleep(TICK);
        EnterCriticalSection(&cs);
        if (finished == 1)
        {
            LeaveCriticalSection(&cs);
            return 0;
        }
        gameTime += TICK;
        attackTimer += TICK;
        specialTimer += TICK;
        if (attackTimer >= boss.attackCooldown * 1000)
        {
            attackTimer = 0;
            int count = countAlive();
            if (count > 0)
            {
                int k = rand() % count;
                int target = 0;
                for (int i = 0; i < n; i++)
                {
                    if (players[i].alive == 1)
                    {
                        if (k == 0)
                            target = i;
                        k--;
                    }
                }
                printTime();
                cout << "Баюм атакует " << players[target].name << endl;
                SetEvent(evHit[target]);
            }
        }
        if (specialTimer >= boss.specialCooldown * 1000)
        {
            specialTimer = 0;
            int count = countAlive();
            if (count > 0)
            {
                bossSpecialDamage = static_cast<int>(boss.specialDamage * (1 - 0.05 * (count - 1)));
                printTime();
                cout << "Баюм применяет специальную атаку по всем живым игрокам (" << count << ")" << endl;
                for (int i = 0; i < n; i++)
                {
                    if (players[i].alive == 1)
                        SetEvent(evSpecial[i]);
                }
            }
        }
        LeaveCriticalSection(&cs);
    }
}

DWORD WINAPI PlayerThread(LPVOID p)
{
    int id = *(int*)p;
    int attackTimer = 0;
    int specialTimer = 0;
    if (waitEvent(evStart) == 0)
        return 0;
    while (true)
    {
        if (waitEvent(evRun) == 0)
            return 0;
        Sleep(TICK);
        EnterCriticalSection(&cs);
        if (finished == 1 || players[id].alive == 0)
        {
            LeaveCriticalSection(&cs);
            return 0;
        }
        if (WaitForSingleObject(evHit[id], 0) == WAIT_OBJECT_0)
            takeDamage(id, boss.damage);
        if (players[id].alive == 1 && WaitForSingleObject(evSpecial[id], 0) == WAIT_OBJECT_0)
            takeDamage(id, bossSpecialDamage);
        if (players[id].alive == 1 && finished == 0)
        {
            attackTimer += TICK;
            specialTimer += TICK;
            if (attackTimer >= players[id].attackCooldown * 1000)
            {
                attackTimer = 0;
                hitBoss(id, players[id].damage, 0);
            }
            if (finished == 0 && specialTimer >= players[id].specialCooldown * 1000)
            {
                specialTimer = 0;
                hitBoss(id, players[id].specialDamage, 1);
            }
        }
        LeaveCriticalSection(&cs);
    }
}

int main(int argc, char* argv[])
{
    setlocale(0, "rus");
    srand(time(NULL));
    if (argc < 2)
    {
        cout << "Не указано количество игроков" << endl;
        _getch();
        return 1;
    }
    n = stoi(argv[1]);
    if (n < 1 || n > 10)
    {
        cout << "Количество игроков должно быть от 1 до 10" << endl;
        _getch();
        return 1;
    }

    char names[10][20] = { "Игрок 1", "Игрок 2", "Игрок 3", "Игрок 4", "Игрок 5",
                           "Игрок 6", "Игрок 7", "Игрок 8", "Игрок 9", "Игрок 10" };
    for (int i = 0; i < n; i++)
        strcpy(players[i].name, names[i]);

    evStart = CreateEvent(NULL, TRUE, FALSE, L"Raid_Start");
    evRun = CreateEvent(NULL, TRUE, TRUE, L"Raid_Run");
    evStop = CreateEvent(NULL, TRUE, FALSE, L"Raid_Stop");
    for (int i = 0; i < n; i++)
    {
        evHit[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
        evSpecial[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
    }
    InitializeCriticalSection(&cs);

    HANDLE threads[11];
    DWORD threadId;
    int ids[10];
    threads[0] = CreateThread(NULL, 0, BossThread, NULL, 0, &threadId);
    for (int i = 0; i < n; i++)
    {
        ids[i] = i;
        threads[i + 1] = CreateThread(NULL, 0, PlayerThread, &ids[i], 0, &threadId);
    }
    cout << "Игровой сервер запущен, игроков: " << n << ". Ждём команду старта" << endl;

    WaitForMultipleObjects(n + 1, threads, TRUE, INFINITE);

    cout << endl << "Сражение завершено" << endl;
    if (winner == 1)
        cout << "Победитель: игроки" << endl;
    else if (winner == 2)
        cout << "Победитель: Баюм" << endl;
    else
        cout << "Сражение прервано досрочно, победителя нет" << endl;
    cout << "Продолжительность боя: " << gameTime << " мс" << endl;

    int used[10] = { 0 };
    cout << "Лучшие по суммарному урону:" << endl;
    for (int k = 0; k < 3 && k < n; k++)
    {
        int best = -1;
        for (int i = 0; i < n; i++)
        {
            if (used[i] == 0 && (best == -1 || players[i].totalDamage > players[best].totalDamage))
                best = i;
        }
        used[best] = 1;
        cout << k + 1 << ". " << players[best].name << " - " << players[best].totalDamage << endl;
    }

    for (int i = 0; i < n + 1; i++)
        CloseHandle(threads[i]);
    for (int i = 0; i < n; i++)
    {
        CloseHandle(evHit[i]);
        CloseHandle(evSpecial[i]);
    }
    CloseHandle(evStart);
    CloseHandle(evRun);
    CloseHandle(evStop);
    DeleteCriticalSection(&cs);
    _getch();
    return 0;
}