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

namespace {
	QString priorityName(int priority) {
		switch (priority) {
			case 1:  return QStringLiteral("Mały");
			case 3:  return QStringLiteral("Wysoki");
			default: return QStringLiteral("Średni");
		}
	}
}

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
    m_taskTable->setRowCount(0);

    QSqlQuery query(m_databaseManager.database());
	if (!query.exec(QStringLiteral(
			"SELECT id, title, subject, deadline, priority, status "
			"FROM tasks ORDER BY date(deadline), id DESC"))) {
		QMessageBox::warning(this,
			QStringLiteral("Error bazy danych"),
			QStringLiteral("Nie udało się wczytać zadań:\n%1").arg(query.lastError().text()));
		return;
    }

    while (query.next()) {
        const int row = m_taskTable->rowCount();
        m_taskTable->insertRow(row);

        const int id = query.value(0).toInt();
        const QString title = query.value(1).toString();
        const QString subject = query.value(2).toString();
        const QString deadline = query.value(3).toString();
        const int priority = query.value(4).toInt();
        const int status = query.value(5).toInt();

        const QDate parsedDate = QDate::fromString(deadline, Qt::ISODate);
        const QString displayDate = parsedDate.isValid()
            ? parsedDate.toString(QStringLiteral("dd MMM yyyy"))
            : deadline;

        m_taskTable->setItem(row, 0, new QTableWidgetItem(QString::number(id)));
        m_taskTable->setItem(row, 1, new QTableWidgetItem(title));
        m_taskTable->setItem(row, 2, new QTableWidgetItem(subject));
        m_taskTable->setItem(row, 3, new QTableWidgetItem(displayDate));

        auto* priorityItem = new QTableWidgetItem(priorityName(priority));
        if (priority == 3) {
            priorityItem->setForeground(QBrush(QColor(QStringLiteral("#b91c1c"))));
		} else if (priority == 1) {
            priorityItem->setForeground(QBrush(QColor(QStringLiteral("#64748b"))));
		} else {
            priorityItem->setForeground(QBrush(QColor(QStringLiteral("#a16207"))));
		}
        m_taskTable->setItem(row, 4, priorityItem);

        auto* statusItem = new QTableWidgetItem(
            status == 2 ? QStringLiteral("Zrobiony") : QStringLiteral("Niezrobiony"));
        if (status == 2) {
            statusItem->setForeground(QBrush(QColor(QStringLiteral("#15803d"))));
		}
        m_taskTable->setItem(row, 5, statusItem);

        m_taskTable->setRowHeight(row, 32);
    }

    applySearch(m_searchEdit->text());
    updateStatistics();
}

void MainWindow::saveTask() {
    const QString title = m_titleEdit->text().trimmed();
    const QString subject = m_subjectEdit->text().trimmed();

    if (title.isEmpty()) {
        QMessageBox::information(this,
            QStringLiteral("Brak nazwy zadania"),
            QStringLiteral("Proszę podać nazwę zadanio."));
        m_titleEdit->setFocus();
        return;
    }

    QSqlQuery query(m_databaseManager.database());

    if (m_editingTaskId >= 0) {
        query.prepare(QStringLiteral(
            "UPDATE tasks SET title = :title, subject = :subject, "
            "deadline = :deadline, priority = :priority WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), m_editingTaskId);
    } else {
        query.prepare(QStringLiteral(
            "INSERT INTO tasks (title, subject, deadline, priority, status) "
            "VALUES (:title, :subject, :deadline, :priority, 0)"));
    }

    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":subject"), subject);
    query.bindValue(QStringLiteral(":deadline"), m_deadlineEdit->date().toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":priority"), m_priorityCombo->currentData().toInt());

    if (!query.exec()) {
        QMessageBox::warning(this,
			QStringLiteral("Error bazy danych"),
            QStringLiteral("Nie udało się zapisać zadania:\n%1").arg(query.lastError().text()));
        return;
    }

    const bool wasEditing = (m_editingTaskId >= 0);
    cancelEditing();
    loadTasks();

    statusBar()->showMessage(wasEditing
		? QStringLiteral("Zadanie zaktualizowane.")
        : QStringLiteral("Zadanie dodane."),
		3000);
}

void MainWindow::editSelectedTask() {
    const int row = m_taskTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this,
			QStringLiteral("Nie wybrano zadania."),
			QStringLiteral("Wybierz zadanie do edycji."));
        return;
    }

    const int taskId = m_taskTable->item(row, 0)->text().toInt();

    QSqlQuery query(m_databaseManager.database());
    query.prepare(QStringLiteral(
        "SELECT title, subject, deadline, priority FROM tasks WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), taskId);

    if (!query.exec() || !query.next()) {
        QMessageBox::warning(this,
			QStringLiteral("Error bazy danych"),
            QStringLiteral("Nie można pobrać wybranego zadania:\n%1").arg(query.lastError().text()));
        return;
    }

    m_editingTaskId = taskId;
    m_titleEdit->setText(query.value(0).toString());
    m_subjectEdit->setText(query.value(1).toString());

    const QDate deadline = QDate::fromString(query.value(2).toString(), Qt::ISODate);
    if (deadline.isValid()) {
        m_deadlineEdit->setDate(deadline);
	}

    const int priorityIndex = m_priorityCombo->findData(query.value(3).toInt());
    if (priorityIndex >= 0) {
        m_priorityCombo->setCurrentIndex(priorityIndex);
	}

    m_saveButton->setText(QStringLiteral("Zapisz zmiany"));
    m_cancelButton->show();
    m_titleEdit->setFocus();
    statusBar()->showMessage(QStringLiteral("Edytuję wybrane zadanie."), 3000);
}

void MainWindow::deleteSelectedTask() {
    const int row = m_taskTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this,
			QStringLiteral("Nie wybrano zadania"),
			QStringLiteral("Wybierz zadanie do usunięcia."));
        return;
    }

    const int taskId = m_taskTable->item(row, 0)->text().toInt();
    const QString taskTitle = m_taskTable->item(row, 1)->text();

    const auto answer = QMessageBox::question(
        this,
        QStringLiteral("Usuń zadanie"),
        QStringLiteral("Czy jesteś pewny, że chcesz usunąć '%1'?").arg(taskTitle),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (answer != QMessageBox::Yes) {
        return;
	}

    QSqlQuery query(m_databaseManager.database());
    query.prepare(QStringLiteral("DELETE FROM tasks WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), taskId);

    if (!query.exec()) {
        QMessageBox::warning(this,
			QStringLiteral("Error bazy danych"),
            QStringLiteral("Nie można usunąć zadania:\n%1").arg(query.lastError().text()));
        return;
    }

    if (m_editingTaskId == taskId) {
        cancelEditing();
	}

    loadTasks();
    statusBar()->showMessage(QStringLiteral("Zadanie usunięte"), 3000);
}

void MainWindow::toggleSelectedTaskStatus() {
    const int row = m_taskTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this,
			QStringLiteral("Nie wybrano zadania"),
			QStringLiteral("Wybierz zadanie, które chcesz oznaczyć jako zrobione lub niezrobione."));
        return;
    }

    const int taskId = m_taskTable->item(row, 0)->text().toInt();

    QSqlQuery query(m_databaseManager.database());
    query.prepare(QStringLiteral(
        "UPDATE tasks SET status = CASE WHEN status = 2 THEN 0 ELSE 2 END "
        "WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), taskId);

    if (!query.exec()) {
        QMessageBox::warning(this,
            QStringLiteral("Error bazy danych"),
			QStringLiteral("Nie można zaktualizować statusu zadania:\n%1")
                                 .arg(query.lastError().text()));
        return;
    }

    loadTasks();
    statusBar()->showMessage(QStringLiteral("Status zadania zaktualizowany."), 3000);
}

void MainWindow::cancelEditing() {
    m_editingTaskId = -1;
    clearForm();
    m_saveButton->setText(QStringLiteral("Dodaj zadanie"));
    m_cancelButton->hide();
}

void MainWindow::applySearch(const QString &text) {
    const QString searchText = text.trimmed();

    for (int row = 0; row < m_taskTable->rowCount(); ++row) {
        const QString title = m_taskTable->item(row, 1)->text();
        const QString subject = m_taskTable->item(row, 2)->text();
        const bool matches = title.contains(searchText, Qt::CaseInsensitive) ||
							 subject.contains(searchText, Qt::CaseInsensitive);
        m_taskTable->setRowHidden(row, !matches);
    }
}

void MainWindow::updateStatistics() {
    QSqlQuery query(m_databaseManager.database());
    if (!query.exec(QStringLiteral(
			"SELECT COUNT(*), COALESCE(SUM(CASE WHEN status = 2 THEN 1 ELSE 0 END), 0) "
            "FROM tasks"))) {
        return;
    }

    if (query.next()) {
        const int total = query.value(0).toInt();
        const int completed = query.value(1).toInt();
        const int pending = total - completed;

        m_totalLabel->setText(QStringLiteral("Łączna liczba zadań: %1").arg(total));
        m_completedLabel->setText(QStringLiteral("Zrobione: %1").arg(completed));
        m_pendingLabel->setText(QStringLiteral("Niezrobione: %1").arg(pending));
    }
}

void MainWindow::clearForm() {
    m_titleEdit->clear();
    m_subjectEdit->clear();
    m_deadlineEdit->setDate(QDate::currentDate());
    m_priorityCombo->setCurrentIndex(1);
}

