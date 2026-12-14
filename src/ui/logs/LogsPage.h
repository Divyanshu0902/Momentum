#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace momentum {

class LogsPage : public QWidget {
    Q_OBJECT
public:
    explicit LogsPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();

private slots:
    void openManualEntryDialog();

private:
    ApplicationController& m_app;
    QComboBox* m_typeFilter = nullptr;
    QLineEdit* m_searchInput = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QTableWidget* m_sessionsTable = nullptr;
};

} // namespace momentum
