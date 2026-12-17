#include "PipeWireCaptureToolbar.hpp"

#include <OBSApp.hpp>

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

PipeWireCaptureToolbar::PipeWireCaptureToolbar(QWidget *parent, OBSSource source)
	: SourceToolbar(parent, source),
	  statusLabel(new QLabel(this)),
	  retryButton(new QPushButton(QTStr("ContextBar.PipeWireCapture.Retry"), this))
{
	statusLabel->setObjectName("pipeWireCaptureStatus");
	retryButton->setObjectName("retryPipeWireCapture");
	retryButton->setToolTip(QTStr("ContextBar.PipeWireCapture.Retry.Tooltip"));
	statusLabel->hide();
	retryButton->hide();

	auto *layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(statusLabel);
	layout->addWidget(retryButton);
	layout->addStretch();

	connect(retryButton, &QPushButton::clicked, this, [this] {
		PipeWireCapture::Retry(GetSource());
		Update();
	});

	// Only the selected source has a toolbar, and hidden toolbars need no updates.
	auto *timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, [this] {
		if (isVisible()) {
			Update();
		}
	});
	timer->start(500);
	Update();
}

void PipeWireCaptureToolbar::Update()
{
	using PipeWireCapture::Status;
	const auto status = PipeWireCapture::GetStatus(GetSource());
	if (status == lastStatus) {
		return;
	}
	lastStatus = status;

	const bool supported = status != Status::Unsupported;
	statusLabel->setVisible(supported);
	retryButton->setVisible(supported);
	retryButton->setEnabled(supported && status != Status::Unselected);

	switch (status) {
	case Status::Unselected:
		statusLabel->setText(QTStr("ContextBar.PipeWireCapture.Unselected"));
		break;
	case Status::Waiting:
		statusLabel->setText(QTStr("ContextBar.PipeWireCapture.Waiting"));
		break;
	case Status::Live:
		statusLabel->setText(QTStr("ContextBar.PipeWireCapture.Live"));
		break;
	case Status::Failed:
		statusLabel->setText(QTStr("ContextBar.PipeWireCapture.Failed"));
		break;
	case Status::Unsupported:
		break;
	}
}
