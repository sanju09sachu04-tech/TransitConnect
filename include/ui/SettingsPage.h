#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QWidget>

class QSpinBox;
class QLabel;

class SettingsPage : public QWidget
{
public:
    explicit SettingsPage(QWidget *parent = nullptr);

private:
    QSpinBox *transferBufferInput;
    QSpinBox *lowRiskInput;
    QSpinBox *mediumRiskInput;

    QLabel *statusLabel;

    void setupUI();
    void loadSettings();
    void saveSettings();
    void resetSettings();
};

#endif