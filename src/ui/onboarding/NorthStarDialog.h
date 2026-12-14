#pragma once

#include "../../core/ApplicationController.h"

#include <QDialog>
#include <QList>

class QLineEdit;
class QTextEdit;
class QComboBox;
class QListWidget;

namespace momentum {

class NorthStarDialog : public QDialog {
    Q_OBJECT
public:
    explicit NorthStarDialog(ApplicationController& app, bool isOnboarding, QWidget* parent = nullptr);

private slots:
    void saveNorthStarAnswers();
    void addPersonalReminder();
    void toggleSelectedReminder();
    void deleteSelectedReminder();
    void addNegativeThought();
    void deleteSelectedThought();

private:
    void reloadReminders();
    void reloadThoughts();

    ApplicationController& m_app;
    bool m_isOnboarding;
    QList<QPair<QString, QTextEdit*>> m_questionEditors;

    QComboBox* m_remCategory = nullptr;
    QLineEdit* m_remMessage = nullptr;
    QListWidget* m_remList = nullptr;

    QLineEdit* m_negInput = nullptr;
    QLineEdit* m_altInput = nullptr;
    QListWidget* m_thoughtList = nullptr;
};

} // namespace momentum
