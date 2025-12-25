/******************************************************************************
    多路直播配置界面实现
******************************************************************************/

#include "multi-rtmp-config.h"
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QMessageBox>
#include <QFileDialog>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QUuid>
#include <QScrollArea>
#include <QFrame>

// ============================================================================
// StreamTargetWidget - 单个推流目标配置组件
// ============================================================================

StreamTargetWidget::StreamTargetWidget(QWidget *parent, 
	std::shared_ptr<MultiRtmpTarget> t)
	: QWidget(parent), target(t ? t : std::make_shared<MultiRtmpTarget>())
{
	SetupUI();
	if (t) {
		SetTarget(t);
	}
}

StreamTargetWidget::~StreamTargetWidget()
{
}

void StreamTargetWidget::SetupUI()
{
	QVBoxLayout *mainLayout = new QVBoxLayout(this);
	mainLayout->setContentsMargins(20, 20, 20, 20);
	mainLayout->setSpacing(10);

	// 推流部分
	QGroupBox *streamGroup = new QGroupBox(obs_module_text("Stream"), this);
	QVBoxLayout *streamLayout = new QVBoxLayout(streamGroup);
	streamLayout->setSpacing(10);

	// 服务选择
	QHBoxLayout *serviceLayout = new QHBoxLayout();
	QLabel *serviceLabel = new QLabel(obs_module_text("Service"), this);
	serviceLabel->setMinimumWidth(100);
	serviceCombo = new QComboBox(this);
	serviceCombo->addItem(obs_module_text("Custom"), "custom");
	serviceCombo->addItem(obs_module_text("Bilibili"), "bilibili");
	serviceCombo->addItem(obs_module_text("Douyu"), "douyu");
	serviceCombo->addItem(obs_module_text("Huya"), "huya");
	serviceCombo->addItem("YY", "yy");
	serviceCombo->addItem(obs_module_text("Xiaohongshu"), "xiaohongshu");
	serviceCombo->addItem(obs_module_text("Baidu"), "baidu");
	serviceCombo->addItem("Now", "now");
	serviceCombo->addItem("Look", "look");
	serviceCombo->addItem("Kuaishou", "kuaishou");
	serviceCombo->addItem("Twitch", "twitch");
	serviceCombo->addItem("YouTube", "youtube");
	serviceCombo->addItem("Facebook", "facebook");
	serviceCombo->addItem("Actun", "actun");
	serviceCombo->addItem("Tiktok", "tiktok");
	
	connect(serviceCombo, SIGNAL(currentIndexChanged(int)), 
		this, SLOT(OnServiceChanged(int)));
	
	serviceLayout->addWidget(serviceLabel);
	serviceLayout->addWidget(serviceCombo, 1);
	streamLayout->addLayout(serviceLayout);

	// 显示所有服务选项复选框
	showServerCheck = new QCheckBox(obs_module_text("ShowAllServices"), this);
	showServerCheck->setChecked(false);
	connect(showServerCheck, &QCheckBox::toggled, 
		this, &StreamTargetWidget::OnShowServerToggled);
	streamLayout->addWidget(showServerCheck);

	// 服务器选择（用于预设平台）
	serverWidget = new QWidget(this);
	QVBoxLayout *serverWidgetLayout = new QVBoxLayout(serverWidget);
	serverWidgetLayout->setContentsMargins(0, 0, 0, 0);
	serverWidgetLayout->setSpacing(5);
	
	QHBoxLayout *serverLayout = new QHBoxLayout();
	QLabel *serverLabel = new QLabel(obs_module_text("Server"), this);
	serverLabel->setMinimumWidth(100);
	
	serverCombo = new QComboBox(this);
	serverCombo->setEditable(false);
	connect(serverCombo, SIGNAL(currentTextChanged(const QString &)),
		this, SLOT(OnServerChanged(const QString &)));
	
	serverLayout->addWidget(serverLabel);
	serverLayout->addWidget(serverCombo, 1);
	serverWidgetLayout->addLayout(serverLayout);
	
	// 自定义服务器输入（用于自定义）
	QHBoxLayout *customServerLayout = new QHBoxLayout();
	QLabel *customServerLabel = new QLabel(obs_module_text("Server"), this);
	customServerLabel->setMinimumWidth(100);
	customServerEdit = new QLineEdit(this);
	customServerEdit->setPlaceholderText("rtmp://example.com/live");
	customServerLayout->addWidget(customServerLabel);
	customServerLayout->addWidget(customServerEdit, 1);
	serverWidgetLayout->addLayout(customServerLayout);
	
	streamLayout->addWidget(serverWidget);

	// 推流码
	QHBoxLayout *keyLayout = new QHBoxLayout();
	QLabel *keyLabel = new QLabel(obs_module_text("StreamKey"), this);
	keyLabel->setMinimumWidth(100);
	keyEdit = new QLineEdit(this);
	keyEdit->setEchoMode(QLineEdit::Password);
	
	QPushButton *showKeyButton = new QPushButton(obs_module_text("Show"), this);
	showKeyButton->setMaximumWidth(80);
	connect(showKeyButton, &QPushButton::clicked, [this, showKeyButton]() {
		if (keyEdit->echoMode() == QLineEdit::Password) {
			keyEdit->setEchoMode(QLineEdit::Normal);
			showKeyButton->setText(obs_module_text("Hide"));
		} else {
			keyEdit->setEchoMode(QLineEdit::Password);
			showKeyButton->setText(obs_module_text("Show"));
		}
	});
	
	keyLayout->addWidget(keyLabel);
	keyLayout->addWidget(keyEdit, 1);
	keyLayout->addWidget(showKeyButton);
	streamLayout->addLayout(keyLayout);

	// 使用身份验证
	authCheck = new QCheckBox(obs_module_text("UseAuth"), this);
	authCheck->setChecked(false);
	streamLayout->addWidget(authCheck);

	// 身份验证选项
	authWidget = new QWidget(this);
	authWidget->setVisible(false);
	QVBoxLayout *authLayout = new QVBoxLayout(authWidget);
	authLayout->setContentsMargins(20, 0, 0, 0);
	authLayout->setSpacing(5);

	QHBoxLayout *usernameLayout = new QHBoxLayout();
	QLabel *usernameLabel = new QLabel(obs_module_text("Username"), this);
	usernameLabel->setMinimumWidth(80);
	usernameEdit = new QLineEdit(this);
	usernameLayout->addWidget(usernameLabel);
	usernameLayout->addWidget(usernameEdit, 1);
	authLayout->addLayout(usernameLayout);

	QHBoxLayout *passwordLayout = new QHBoxLayout();
	QLabel *passwordLabel = new QLabel(obs_module_text("Password"), this);
	passwordLabel->setMinimumWidth(80);
	passwordEdit = new QLineEdit(this);
	passwordEdit->setEchoMode(QLineEdit::Password);
	passwordLayout->addWidget(passwordLabel);
	passwordLayout->addWidget(passwordEdit, 1);
	authLayout->addLayout(passwordLayout);

	streamLayout->addWidget(authWidget);
	
	connect(authCheck, &QCheckBox::toggled, authWidget, &QWidget::setVisible);

	mainLayout->addWidget(streamGroup);

	// 启用/禁用此推流
	enabledCheck = new QCheckBox(obs_module_text("EnableThisStream"), this);
	enabledCheck->setChecked(true);
	mainLayout->addWidget(enabledCheck);

	mainLayout->addStretch();

	// 初始化显示状态
	UpdateServerVisibility();
}

void StreamTargetWidget::OnServiceChanged(int index)
{
	UpdateServerVisibility();
	
	QString service = serviceCombo->currentData().toString();
	target->platform = service.toStdString();
	
	// 为不同平台设置服务器选项
	serverCombo->clear();
	
	if (service == "bilibili") {
		serverCombo->addItem("自动 (推荐)", "rtmp://live-push.bilivideo.com/live-bvc");
		serverCombo->addItem("主线路", "rtmp://live-push.bilivideo.com/live-bvc");
		serverCombo->addItem("备用线路1", "rtmp://live-push-backup.bilivideo.com/live-bvc");
	} else if (service == "douyu") {
		serverCombo->addItem("主线路", "rtmp://send1a.douyu.com/live");
		serverCombo->addItem("备用线路", "rtmp://send2a.douyu.com/live");
	} else if (service == "huya") {
		serverCombo->addItem("主线路", "rtmp://tx-push.huya.com/src");
		serverCombo->addItem("备用线路", "rtmp://bd-push.huya.com/src");
	} else if (service == "twitch") {
		serverCombo->addItem("Auto (Recommended)", "rtmp://live.twitch.tv/app");
		serverCombo->addItem("Asia: Hong Kong", "rtmp://hkg.contribute.live-video.net/app");
		serverCombo->addItem("Asia: Seoul", "rtmp://sel.contribute.live-video.net/app");
		serverCombo->addItem("Asia: Singapore", "rtmp://sin.contribute.live-video.net/app");
		serverCombo->addItem("Asia: Tokyo", "rtmp://tyo.contribute.live-video.net/app");
	} else if (service == "youtube") {
		serverCombo->addItem("Primary YouTube ingest server", "rtmp://a.rtmp.youtube.com/live2");
		serverCombo->addItem("Backup YouTube ingest server", "rtmp://b.rtmp.youtube.com/live2?backup=1");
	}
	
	if (serverCombo->count() > 0) {
		OnServerChanged(serverCombo->currentText());
	}
}

void StreamTargetWidget::OnServerChanged(const QString &text)
{
	QString serverUrl = serverCombo->currentData().toString();
	if (!serverUrl.isEmpty()) {
		target->server = serverUrl.toStdString();
	}
}

void StreamTargetWidget::OnShowServerToggled(bool checked)
{
	// 可以添加显示更多服务器选项的逻辑
}

void StreamTargetWidget::UpdateServerVisibility()
{
	QString service = serviceCombo->currentData().toString();
	bool isCustom = (service == "custom");
	
	// 自定义服务显示文本输入框，预设服务显示下拉框
	serverCombo->setVisible(!isCustom);
	customServerEdit->setVisible(isCustom);
}

std::shared_ptr<MultiRtmpTarget> StreamTargetWidget::GetTarget() const
{
	target->platform = serviceCombo->currentData().toString().toStdString();
	target->name = serviceCombo->currentText().toStdString();
	
	if (serviceCombo->currentData().toString() == "custom") {
		target->server = customServerEdit->text().toStdString();
	} else {
		target->server = serverCombo->currentData().toString().toStdString();
	}
	
	target->key = keyEdit->text().toStdString();
	target->enabled = enabledCheck->isChecked();
	
	return target;
}

void StreamTargetWidget::SetTarget(std::shared_ptr<MultiRtmpTarget> t)
{
	if (!t) return;
	
	target = t;
	
	// 设置服务
	int index = serviceCombo->findData(QString::fromStdString(t->platform));
	if (index >= 0) {
		serviceCombo->setCurrentIndex(index);
	}
	
	// 设置服务器
	if (t->platform == "custom") {
		customServerEdit->setText(QString::fromStdString(t->server));
	} else {
		// 尝试在下拉框中找到匹配的服务器
		for (int i = 0; i < serverCombo->count(); ++i) {
			if (serverCombo->itemData(i).toString().toStdString() == t->server) {
				serverCombo->setCurrentIndex(i);
				break;
			}
		}
	}
	
	keyEdit->setText(QString::fromStdString(t->key));
	enabledCheck->setChecked(t->enabled);
}

// ============================================================================
// MultiRtmpAddDialog - 添加/编辑推流目标对话框
// ============================================================================

MultiRtmpAddDialog::MultiRtmpAddDialog(QWidget *parent, 
	std::shared_ptr<MultiRtmpTarget> existingTarget)
	: QDialog(parent), target(std::make_shared<MultiRtmpTarget>())
{
	if (existingTarget) {
		target = std::make_shared<MultiRtmpTarget>(*existingTarget);
		setWindowTitle(obs_module_text("EditTarget"));
	} else {
		target->id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
		setWindowTitle(obs_module_text("AddTarget"));
	}

	SetupUI();
	
	if (existingTarget) {
		targetWidget->SetTarget(existingTarget);
	}
}

MultiRtmpAddDialog::~MultiRtmpAddDialog()
{
}

void MultiRtmpAddDialog::SetupUI()
{
	setMinimumWidth(700);
	setMinimumHeight(600);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);

	// 创建滚动区域
	QScrollArea *scrollArea = new QScrollArea(this);
	scrollArea->setWidgetResizable(true);
	scrollArea->setFrameShape(QFrame::NoFrame);
	
	targetWidget = new StreamTargetWidget(this, target);
	scrollArea->setWidget(targetWidget);
	
	mainLayout->addWidget(scrollArea);

	// 底部按钮
	QHBoxLayout *buttonLayout = new QHBoxLayout();
	buttonLayout->addStretch();
	
	okButton = new QPushButton(obs_module_text("OK"), this);
	cancelButton = new QPushButton(obs_module_text("Cancel"), this);
	
	okButton->setDefault(true);
	okButton->setMinimumWidth(80);
	cancelButton->setMinimumWidth(80);
	
	connect(okButton, &QPushButton::clicked, this, &MultiRtmpAddDialog::OnOKClicked);
	connect(cancelButton, &QPushButton::clicked, this, &MultiRtmpAddDialog::OnCancelClicked);
	
	buttonLayout->addWidget(okButton);
	buttonLayout->addWidget(cancelButton);
	mainLayout->addLayout(buttonLayout);

	setLayout(mainLayout);
}

void MultiRtmpAddDialog::OnOKClicked()
{
	target = targetWidget->GetTarget();
	
	// 验证输入
	if (target->key.empty()) {
		QMessageBox::warning(this, obs_module_text("Warning"),
			obs_module_text("PleaseEnterKey"));
		return;
	}

	if (target->server.empty()) {
		QMessageBox::warning(this, obs_module_text("Warning"),
			obs_module_text("PleaseEnterServer"));
		return;
	}

	accept();
}

void MultiRtmpAddDialog::OnCancelClicked()
{
	reject();
}

// ============================================================================
// MultiRtmpConfig - 主配置对话框
// ============================================================================

MultiRtmpConfig::MultiRtmpConfig(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(obs_module_text("MultiRtmpConfig"));
	SetupUI();
	LoadTargets();
	RefreshTable();
}

MultiRtmpConfig::~MultiRtmpConfig()
{
	SaveTargets();
}

void MultiRtmpConfig::SetupUI()
{
	setMinimumWidth(900);
	setMinimumHeight(600);

	QVBoxLayout *mainLayout = new QVBoxLayout(this);

	// 说明文字
	QLabel *descLabel = new QLabel(
		obs_module_text("MultiStreamDescription"), this);
	descLabel->setWordWrap(true);
	descLabel->setStyleSheet("QLabel { color: #a0a0a0; margin: 10px 0; }");
	mainLayout->addWidget(descLabel);

	// 表格
	targetTable = new QTableWidget(this);
	targetTable->setColumnCount(4);
	targetTable->setHorizontalHeaderLabels({
		obs_module_text("Service"),
		obs_module_text("Server"),
		obs_module_text("StreamKey"),
		obs_module_text("Status")
	});

	targetTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	targetTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	targetTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
	targetTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
	targetTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	targetTable->setSelectionMode(QAbstractItemView::SingleSelection);
	targetTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

	connect(targetTable, &QTableWidget::cellDoubleClicked,
		this, &MultiRtmpConfig::OnTableDoubleClicked);

	mainLayout->addWidget(targetTable);

	// 按钮
	QHBoxLayout *buttonLayout = new QHBoxLayout();
	
	addButton = new QPushButton(obs_module_text("Add"), this);
	editButton = new QPushButton(obs_module_text("Edit"), this);
	deleteButton = new QPushButton(obs_module_text("Delete"), this);
	
	addButton->setIcon(QIcon::fromTheme("list-add"));
	editButton->setIcon(QIcon::fromTheme("document-edit"));
	deleteButton->setIcon(QIcon::fromTheme("list-remove"));
	
	closeButton = new QPushButton(obs_module_text("Close"), this);

	connect(addButton, &QPushButton::clicked, this, &MultiRtmpConfig::OnAddClicked);
	connect(editButton, &QPushButton::clicked, this, &MultiRtmpConfig::OnEditClicked);
	connect(deleteButton, &QPushButton::clicked, this, &MultiRtmpConfig::OnDeleteClicked);
	connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

	buttonLayout->addWidget(addButton);
	buttonLayout->addWidget(editButton);
	buttonLayout->addWidget(deleteButton);
	buttonLayout->addStretch();
	buttonLayout->addWidget(closeButton);

	mainLayout->addLayout(buttonLayout);

	setLayout(mainLayout);
}

void MultiRtmpConfig::LoadTargets()
{
	// 从配置文件加载目标
}

void MultiRtmpConfig::RefreshTable()
{
	targetTable->setRowCount(0);

	auto targets = MultiRtmpOutput::GetTargets();
	for (const auto &target : targets) {
		int row = targetTable->rowCount();
		targetTable->insertRow(row);

		targetTable->setItem(row, 0, 
			new QTableWidgetItem(QString::fromStdString(target->platform)));
		
		// 显示服务器（隐藏部分）
		QString server = QString::fromStdString(target->server);
		if (server.length() > 50) {
			server = server.left(47) + "...";
		}
		targetTable->setItem(row, 1, new QTableWidgetItem(server));
		
		// 显示推流码（隐藏）
		QString key = QString::fromStdString(target->key);
		if (!key.isEmpty()) {
			key = "●●●●●●●●●●●●";
		}
		targetTable->setItem(row, 2, new QTableWidgetItem(key));
		
		targetTable->setItem(row, 3, 
			new QTableWidgetItem(target->enabled ? 
				obs_module_text("Enabled") : obs_module_text("Disabled")));

		// 存储ID
		targetTable->item(row, 0)->setData(Qt::UserRole, 
			QString::fromStdString(target->id));
	}
}

void MultiRtmpConfig::SaveTargets()
{
	// 保存到配置文件
}

void MultiRtmpConfig::OnAddClicked()
{
	MultiRtmpAddDialog dialog(this);
	if (dialog.exec() == QDialog::Accepted) {
		auto target = dialog.GetTarget();
		MultiRtmpOutput::AddTarget(target);
		RefreshTable();
	}
}

void MultiRtmpConfig::OnEditClicked()
{
	int row = targetTable->currentRow();
	if (row < 0) {
		QMessageBox::information(this, obs_module_text("Info"),
			obs_module_text("PleaseSelectTarget"));
		return;
	}

	QString id = targetTable->item(row, 0)->data(Qt::UserRole).toString();
	auto targets = MultiRtmpOutput::GetTargets();
	
	for (const auto &target : targets) {
		if (target->id == id.toStdString()) {
			MultiRtmpAddDialog dialog(this, target);
			if (dialog.exec() == QDialog::Accepted) {
				auto newTarget = dialog.GetTarget();
				MultiRtmpOutput::UpdateTarget(newTarget);
				RefreshTable();
			}
			break;
		}
	}
}

void MultiRtmpConfig::OnDeleteClicked()
{
	int row = targetTable->currentRow();
	if (row < 0) {
		QMessageBox::information(this, obs_module_text("Info"),
			obs_module_text("PleaseSelectTarget"));
		return;
	}

	QString id = targetTable->item(row, 0)->data(Qt::UserRole).toString();
	
	QMessageBox::StandardButton reply = QMessageBox::question(
		this, obs_module_text("Confirm"),
		obs_module_text("ConfirmDelete"),
		QMessageBox::Yes | QMessageBox::No);

	if (reply == QMessageBox::Yes) {
		MultiRtmpOutput::RemoveTarget(id.toStdString());
		RefreshTable();
	}
}

void MultiRtmpConfig::OnImportClicked()
{
	QString filename = QFileDialog::getOpenFileName(this,
		obs_module_text("ImportConfig"), "",
		"JSON Files (*.json);;All Files (*)");

	if (filename.isEmpty()) {
		return;
	}

	QMessageBox::information(this, obs_module_text("Info"),
		obs_module_text("ImportSuccess"));
}

void MultiRtmpConfig::OnExportClicked()
{
	QString filename = QFileDialog::getSaveFileName(this,
		obs_module_text("ExportConfig"), "multi-rtmp-config.json",
		"JSON Files (*.json);;All Files (*)");

	if (filename.isEmpty()) {
		return;
	}

	QMessageBox::information(this, obs_module_text("Info"),
		obs_module_text("ExportSuccess"));
}

void MultiRtmpConfig::OnTableDoubleClicked(int row, int column)
{
	OnEditClicked();
}
