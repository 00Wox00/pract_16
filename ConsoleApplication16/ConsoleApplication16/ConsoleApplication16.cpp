#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <Windows.h>
#include <conio.h>
using namespace std;

int main()
{
    setlocale(0, "rus");
    int n;
    cout << "Количество игроков (1-10): ";
    cin >> n;
    if (n < 1 || n > 10)
    {
        cout << "Неверное количество игроков" << endl;
        _getch();
        return 1;
    }

    HANDLE evStart = CreateEvent(NULL, TRUE, FALSE, L"Raid_Start");
    HANDLE evRun = CreateEvent(NULL, TRUE, TRUE, L"Raid_Run");
    HANDLE evStop = CreateEvent(NULL, TRUE, FALSE, L"Raid_Stop");
    if (evStart == NULL || evRun == NULL || evStop == NULL)
    {
        cout << "Не удалось создать события, ошибка " << GetLastError() << endl;
        _getch();
        return 1;
    }

    char cmd[100];
    string num = to_string(n);
    strcpy(cmd, "ConsoleApplication16_2.exe ");
    strcat(cmd, num.c_str());

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi))
    {
        cout << "Не удалось запустить сервер, ошибка " << GetLastError() << endl;
        CloseHandle(evStart);
        CloseHandle(evRun);
        CloseHandle(evStop);
        _getch();
        return 1;
    }

    int choice = -1;
    DWORD code;
    while (choice != 0)
    {
        cout << endl;
        cout << "1 - Старт" << endl;
        cout << "2 - Пауза" << endl;
        cout << "3 - Продолжить" << endl;
        cout << "4 - Досрочное завершение" << endl;
        cout << "0 - Выход" << endl;
        cin >> choice;
        GetExitCodeProcess(pi.hProcess, &code);
        if (code != STILL_ACTIVE)
        {
            cout << "Игровой сервер уже завершил работу" << endl;
            choice = 0;
        }
        else if (choice == 1)
        {
            SetEvent(evStart);
            cout << "Сигнал старта отправлен" << endl;
        }
        else if (choice == 2)
        {
            ResetEvent(evRun);
            cout << "Пауза" << endl;
        }
        else if (choice == 3)
        {
            SetEvent(evRun);
            cout << "Сражение продолжается" << endl;
        }
        else if (choice == 4)
        {
            SetEvent(evStop);
            cout << "Сигнал досрочного завершения отправлен" << endl;
        }
    }

    SetEvent(evStop);
    cout << "Ждём закрытия сервера (нажмите клавишу в его окне)" << endl;
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(evStart);
    CloseHandle(evRun);
    CloseHandle(evStop);
    _getch();

    return 0;
}