#include "main_window.hpp"

#include <QAbstractItemView>
#include <QBrush>
#include <QComboBox>
#include <QColor>
#include <QDate>
#include <QDateEdit>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
	setWindowTitle(QStringLiteral("Kioku - Kalendarz nauki"));
    resize(1000, 700);

    createInterface();

    if (!initializeDatabase()) {
        setEnabled(false);
        return;
    }

    loadTasks();
}

MainWindow::~MainWindow() = default;

bool MainWindow::initializeDatabase() {
    if (!m_databaseManager.openDatabase()) {
        QMessageBox::critical(this, 
			QStringLiteral("Error bazy danych"),
			QStringLiteral("Nie udało się zainicjować bazy danych:\n%1").arg(m_databaseManager.lastError()));
        return false;
    }

    return true;
}

void MainWindow::createInterface() {

}

void MainWindow::loadTasks() {

}

void MainWindow::saveTask() {

}

void MainWindow::editSelectedTask() {

}

void MainWindow::toggleSelectedTaskStatus() {

}

void MainWindow::cancelEditing() {

}

void MainWindow::clearForm() {

}

void MainWindow::applySearch(const QString &text) {

}

void MainWindow::updateStatistics() {

}
