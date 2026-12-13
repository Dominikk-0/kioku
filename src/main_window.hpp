#pragma once

#include <QMainWindow>
#include "database_manager.hpp"

#include <QString>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    bool initializeDatabase();
    void createInterface();
    void loadTasks();
    void saveTask();
    void editSelectedTask();
    void deleteSelectedTask();
    void toggleSelectedTaskStatus();
    void cancelEditing();
    void applySearch(const QString &text);
    void updateStatistics();
    void clearForm();

    DatabaseManager m_databaseManager;
    int m_editingTaskId = -1;

    QLineEdit* m_titleEdit = nullptr;
    QLineEdit* m_subjectEdit = nullptr;
    QDateEdit* m_deadlineEdit = nullptr;
    QComboBox* m_priorityCombo = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QTableWidget *m_taskTable = nullptr;

    QLabel* m_totalLabel = nullptr;
    QLabel* m_completedLabel = nullptr;
    QLabel* m_pendingLabel = nullptr;

    QPushButton* m_saveButton = nullptr;
    QPushButton* m_cancelButton = nullptr;
};
