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
    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(22, 18, 22, 18);
    mainLayout->setSpacing(14);

    auto* titleLabel = new QLabel(QStringLiteral("Kioku"), centralWidget);
    titleLabel->setObjectName(QStringLiteral("appTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Śledź swoje zadania i terminy nauki."), centralWidget);
    subtitleLabel->setObjectName(QStringLiteral("subtitleLabel"));

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    auto* formBox = new QGroupBox(QStringLiteral("Dodaj lub edytuj zadanie"), centralWidget);
    auto* formLayout = new QGridLayout(formBox);
    formLayout->setHorizontalSpacing(12);
    formLayout->setVerticalSpacing(10);

    m_titleEdit = new QLineEdit(formBox);
    m_titleEdit->setPlaceholderText(QStringLiteral("np. Skończyć pracę domową z matematyki"));

    m_subjectEdit = new QLineEdit(formBox);
    m_subjectEdit->setPlaceholderText(QStringLiteral("np. Matematyka"));

    m_deadlineEdit = new QDateEdit(QDate::currentDate(), formBox);
    m_deadlineEdit->setCalendarPopup(true);
    m_deadlineEdit->setDisplayFormat(QStringLiteral("dd MMM yyyy"));

    m_priorityCombo = new QComboBox(formBox);
	m_priorityCombo->setStyleSheet("color: black;");
    m_priorityCombo->addItem(QStringLiteral("Mały"), 1);
    m_priorityCombo->addItem(QStringLiteral("Średni"), 2);
    m_priorityCombo->addItem(QStringLiteral("Wysoki"), 3);
    m_priorityCombo->setCurrentIndex(1);

    formLayout->addWidget(new QLabel(QStringLiteral("Nazwa zadania:"), formBox), 0, 0);
    formLayout->addWidget(m_titleEdit, 0, 1, 1, 3);
    formLayout->addWidget(new QLabel(QStringLiteral("Przedmiot:"), formBox), 1, 0);
    formLayout->addWidget(m_subjectEdit, 1, 1);
    formLayout->addWidget(new QLabel(QStringLiteral("Termin ostateczny:"), formBox), 1, 2);
    formLayout->addWidget(m_deadlineEdit, 1, 3);
    formLayout->addWidget(new QLabel(QStringLiteral("Priorytet:"), formBox), 2, 0);
    formLayout->addWidget(m_priorityCombo, 2, 1);

    auto* formButtonsLayout = new QHBoxLayout;
    m_saveButton = new QPushButton(QStringLiteral("Dodaj zadanie"), formBox);
    m_saveButton->setObjectName(QStringLiteral("primaryButton"));
    m_cancelButton = new QPushButton(QStringLiteral("Anuluj edycję"), formBox);
    m_cancelButton->setObjectName(QStringLiteral("secondaryButton"));
    m_cancelButton->hide();

    formButtonsLayout->addWidget(m_saveButton);
    formButtonsLayout->addWidget(m_cancelButton);
    formLayout->addLayout(formButtonsLayout, 2, 2, 1, 2);

    mainLayout->addWidget(formBox);

    auto* tasksBox = new QGroupBox(QStringLiteral("Moje zadania"), centralWidget);
    auto* tasksLayout = new QVBoxLayout(tasksBox);

	auto* statisticsLayout = new QHBoxLayout;
    statisticsLayout->setSpacing(10);

    m_totalLabel = new QLabel(QStringLiteral("Łączna liczba zadań: 0"), centralWidget);
    m_completedLabel = new QLabel(QStringLiteral("Zrobione: 0"), centralWidget);
    m_pendingLabel = new QLabel(QStringLiteral("Niezrobione: 0"), centralWidget);

    for (QLabel* label : {m_totalLabel, m_completedLabel, m_pendingLabel}) {
        label->setObjectName(QStringLiteral("statLabel"));
        label->setMinimumHeight(42);
        label->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        statisticsLayout->addWidget(label);
    }

    tasksLayout->addLayout(statisticsLayout);

    auto* searchLayout = new QHBoxLayout;
    searchLayout->addWidget(new QLabel(QStringLiteral("Wyszukaj:"), tasksBox));
    m_searchEdit = new QLineEdit(tasksBox);
    m_searchEdit->setPlaceholderText(QStringLiteral("Szukaj według nazwy zadania lub przedmiotu..."));
    searchLayout->addWidget(m_searchEdit, 1);
    tasksLayout->addLayout(searchLayout);

    m_taskTable = new QTableWidget(tasksBox);
    m_taskTable->setColumnCount(6);
    m_taskTable->setHorizontalHeaderLabels({
        QStringLiteral("ID"),
        QStringLiteral("Zadanie"),
        QStringLiteral("Przedmiot"),
        QStringLiteral("Termin ostateczny"),
        QStringLiteral("Piorytet"),
        QStringLiteral("Status")
    });
    m_taskTable->setColumnHidden(0, true);
    m_taskTable->verticalHeader()->setVisible(false);
    m_taskTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_taskTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_taskTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_taskTable->setAlternatingRowColors(true);
    m_taskTable->setShowGrid(false);
    m_taskTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_taskTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_taskTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_taskTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_taskTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_taskTable->setMinimumHeight(260);
    tasksLayout->addWidget(m_taskTable, 1);

    auto* actionLayout = new QHBoxLayout;
    auto* editButton = new QPushButton(QStringLiteral("Edytuj wybrane"), tasksBox);
    editButton->setObjectName(QStringLiteral("secondaryButton"));
    auto* deleteButton = new QPushButton(QStringLiteral("Usuń wybrane"), tasksBox);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));
    auto* completeButton = new QPushButton(QStringLiteral("Oznacz jako zrobione / niezrobione"), tasksBox);
    completeButton->setObjectName(QStringLiteral("primaryButton"));

    actionLayout->addWidget(editButton);
    actionLayout->addWidget(deleteButton);
    actionLayout->addWidget(completeButton);
    actionLayout->addStretch();
    tasksLayout->addLayout(actionLayout);

    mainLayout->addWidget(tasksBox, 1);

    setCentralWidget(centralWidget);

    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f4f6fb; }"
        "QLabel#appTitle { color: #172554; font-size: 26px; font-weight: 700; }"
        "QLabel#subtitleLabel { color: #64748b; font-size: 13px; }"
        "QLabel#statLabel { background: white; color: #1e293b; border: 1px solid #e2e8f0; "
        "border-radius: 8px; padding: 8px 12px; font-weight: 600; }"
        "QGroupBox { background: white; border: 1px solid #e2e8f0; border-radius: 10px; "
        "margin-top: 10px; padding: 12px; font-weight: 600; color: #334155; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }"
        "QLineEdit, QComboBox, QDateEdit { background: #ffffff; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 7px; color: #0f172a; min-height: 20px; }"
        "QLineEdit:focus, QComboBox:focus, QDateEdit:focus { border: 1px solid #3b82f6; }"
        "QPushButton { border: none; border-radius: 6px; padding: 8px 14px; "
        "font-weight: 600; min-height: 18px; }"
        "QPushButton#primaryButton { background: #2563eb; color: white; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; }"
        "QPushButton#secondaryButton { background: #e2e8f0; color: #1e293b; }"
        "QPushButton#secondaryButton:hover { background: #cbd5e1; }"
        "QPushButton#dangerButton { background: #fee2e2; color: #991b1b; }"
        "QPushButton#dangerButton:hover { background: #fecaca; }"
        "QTableWidget { background: white; alternate-background-color: #f8fafc; "
        "border: 1px solid #e2e8f0; border-radius: 6px; color: #1e293b; }"
        "QHeaderView::section { background: #f1f5f9; color: #334155; border: none; "
        "border-bottom: 1px solid #cbd5e1; padding: 9px; font-weight: 600; }"
    ));

    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::saveTask);
    connect(m_cancelButton, &QPushButton::clicked, this, &MainWindow::cancelEditing);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editSelectedTask);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteSelectedTask);
    connect(completeButton, &QPushButton::clicked, this, &MainWindow::toggleSelectedTaskStatus);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::applySearch);
    connect(m_taskTable, &QTableWidget::cellDoubleClicked, this, [this](int, int) { editSelectedTask(); });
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
