/******************************************************************************
    多路直播配置界面
******************************************************************************/

#pragma once

#include <QDialog>
#include <QWidget>
#include <QScrollArea>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QGroupBox>
#include <QTabWidget>
#include <QListWidget>
#include <memory>
#include "multi-rtmp-output.h"

// 单个推流目标的配置界面
class StreamTargetWidget : public QWidget {
	Q_OBJECT

public:
	explicit StreamTargetWidget(QWidget *parent = nullptr,
		std::shared_ptr<MultiRtmpTarget> target = nullptr);
	~StreamTargetWidget();

	std::shared_ptr<MultiRtmpTarget> GetTarget() const;
	void SetTarget(std::shared_ptr<MultiRtmpTarget> target);

private slots:
	void OnServiceChanged(int index);
	void OnServerChanged(const QString &text);
	void OnShowServerToggled(bool checked);

private:
	void SetupUI();
	void UpdateServerVisibility();

private:
	std::shared_ptr<MultiRtmpTarget> target;

	QComboBox *serviceCombo;
	QComboBox *serverCombo;
	QLineEdit *customServerEdit;
	QLineEdit *keyEdit;
	QCheckBox *showServerCheck;
	QCheckBox *authCheck;
	QLineEdit *usernameEdit;
	QLineEdit *passwordEdit;
	QCheckBox *enabledCheck;
	
	QWidget *serverWidget;
	QWidget *authWidget;
};

class MultiRtmpAddDialog : public QDialog {
	Q_OBJECT

public:
	explicit MultiRtmpAddDialog(QWidget *parent = nullptr,
		std::shared_ptr<MultiRtmpTarget> existingTarget = nullptr);
	~MultiRtmpAddDialog();

	std::shared_ptr<MultiRtmpTarget> GetTarget() const { return target; }

private slots:
	void OnOKClicked();
	void OnCancelClicked();

private:
	void SetupUI();

private:
	std::shared_ptr<MultiRtmpTarget> target;
	StreamTargetWidget *targetWidget;
	
	QPushButton *okButton;
	QPushButton *cancelButton;
};

class MultiRtmpConfig : public QDialog {
	Q_OBJECT

public:
	explicit MultiRtmpConfig(QWidget *parent = nullptr);
	~MultiRtmpConfig();

private slots:
	void OnAddClicked();
	void OnEditClicked();
	void OnDeleteClicked();
	void OnImportClicked();
	void OnExportClicked();
	void OnTableDoubleClicked(int row, int column);

private:
	void SetupUI();
	void LoadTargets();
	void RefreshTable();
	void SaveTargets();

private:
	QTableWidget *targetTable;
	QPushButton *addButton;
	QPushButton *editButton;
	QPushButton *deleteButton;
	QPushButton *importButton;
	QPushButton *exportButton;
	QPushButton *closeButton;
};


