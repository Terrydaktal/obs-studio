#pragma once

#include "SourceToolbar.hpp"

#include <utility/PipeWireCapture.hpp>

class QLabel;
class QPushButton;

class PipeWireCaptureToolbar : public SourceToolbar {
	QLabel *statusLabel;
	QPushButton *retryButton;
	PipeWireCapture::Status lastStatus = PipeWireCapture::Status::Unsupported;

public:
	PipeWireCaptureToolbar(QWidget *parent, OBSSource source);
	void Update() override;
};
