#pragma once
#include <Arduino.h>
void classicBegin();
void classicLoop();
bool classicDraw();
void classicDrawBattery();
bool classicTurn(int delta);
bool classicClick();
void classicMenu();
bool classicMenuOpen();
bool classicEOF();
bool classicActive();
void classicStop();

String classicDiagnostics();
