#pragma once

#include "ui/app_settings.h"

#include <QDialog>

// --- Version ------------------------------------------------------------
// settings_dialog.h 0.2.20

// --- Version history ----------------------------------------------------
// v0.2.20: Initial release

class QCheckBox;
class QComboBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;
class QTabWidget;

// Edit > Configure: the dialog "Chrono Disk Map Configuration" (SPECIFICATION.md chapter 14) with its five tabs. It
// works on a copy of the settings: OK hands the copy back, Cancel forgets every change. Its look is reworked later
// (REQUIREMENTS.md R-23).
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    SettingsDialog(const AppSettings& settings, QWidget* parent = nullptr);

    // The settings as the dialog shows them now
    AppSettings settings() const;
    QTabWidget* tabs() const { return m_tabs; }

private:
    QWidget* createGeometryTab();
    QWidget* createAnimationTab();
    QWidget* createBehaviorTab();
    QWidget* createLookTab();
    QWidget* createStylesTab();
    QSlider* addSlider(class QGridLayout* grid, const QString& name, const char* objectName, const QString& low,
                       const QString& high, int value, int minimum = 0, int maximum = 100);
    QCheckBox* makeCheck(const QString& text, const char* objectName, bool on);
    QPushButton* makeSwatch(const char* objectName, const QColor& colour);
    void chooseColour(QPushButton* swatch);
    void showClasses(int select);
    void showSelectedClass();
    void changeSelectedClass();

    AppSettings m_settings;  // what the dialog does not show (the classes' executables flags) comes back unchanged
    QTabWidget* m_tabs = nullptr;
    QComboBox* m_defaultStyle = nullptr;
    QListWidget* m_classes = nullptr;
    QLineEdit* m_classDescription = nullptr;
    QLineEdit* m_classExtensions = nullptr;
    QPushButton* m_classColour = nullptr;
    QList<FileClass> m_fileClasses;
    bool m_showingClass = false;
};
