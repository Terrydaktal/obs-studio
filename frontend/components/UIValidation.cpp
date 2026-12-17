#include "UIValidation.hpp"

#include <OBSApp.hpp>
#include <utility/PipeWireCapture.hpp>

#include <QMessageBox>
#include <QPushButton>
#include <QStringList>

#include "moc_UIValidation.cpp"

static int CountVideoSources()
{
	int count = 0;
	auto countSources = [](void *param, obs_source_t *source) {
		if (!source) {
			return true;
		}

		uint32_t flags = obs_source_get_output_flags(source);
		if ((flags & OBS_SOURCE_VIDEO) != 0) {
			(*static_cast<int *>(param))++;
		}

		return true;
	};

	obs_enum_sources(countSources, &count);
	return count;
}

bool UIValidation::NoSourcesConfirmation(QWidget *parent)
{
	// There are sources, don't need confirmation
	if (CountVideoSources() != 0) {
		return true;
	}

	// Ignore no video if no parent is visible to alert on
	if (!parent->isVisible()) {
		return true;
	}

	QString msg = QTStr("NoSources.Text");
	msg += "\n\n";
	msg += QTStr("NoSources.Text.AddSource");

	QMessageBox messageBox(parent);
	messageBox.setWindowTitle(QTStr("NoSources.Title"));
	messageBox.setText(msg);

	QAbstractButton *yesButton = messageBox.addButton(QTStr("Yes"), QMessageBox::YesRole);
	messageBox.addButton(QTStr("No"), QMessageBox::NoRole);
	messageBox.setIcon(QMessageBox::Question);
	messageBox.exec();

	if (messageBox.clickedButton() != yesButton) {
		return false;
	} else {
		return true;
	}
}

bool UIValidation::PipeWireCaptureConfirmation(QWidget *parent, obs_source_t *programSource)
{
	const auto unready = PipeWireCapture::GetUnreadySources(programSource);
	if (unready.empty()) {
		return true;
	}

	QStringList names;
	for (const auto &source : unready) {
		names.append(QString::fromUtf8(obs_source_get_name(source)));
	}

	QMessageBox warning(parent);
	warning.setIcon(QMessageBox::Warning);
	warning.setWindowTitle(QTStr("ConfirmPipeWireRecording.Title"));
	warning.setTextFormat(Qt::PlainText);
	warning.setText(QTStr("ConfirmPipeWireRecording.Text"));
	warning.setDetailedText(names.join('\n'));
	auto *record = warning.addButton(QTStr("ConfirmPipeWireRecording.RecordAnyway"), QMessageBox::AcceptRole);
	auto *cancel = warning.addButton(QMessageBox::Cancel);
	warning.setDefaultButton(cancel);
	warning.setEscapeButton(cancel);
	warning.exec();
	return warning.clickedButton() == record;
}

StreamSettingsAction UIValidation::StreamSettingsConfirmation(QWidget *parent, OBSService service)
{
	if (obs_service_can_try_to_connect(service)) {
		return StreamSettingsAction::ContinueStream;
	}

	char const *serviceType = obs_service_get_type(service);
	bool isCustomService = (strcmp(serviceType, "rtmp_custom") == 0);

	char const *streamUrl = obs_service_get_connect_info(service, OBS_SERVICE_CONNECT_INFO_SERVER_URL);
	char const *streamKey = obs_service_get_connect_info(service, OBS_SERVICE_CONNECT_INFO_STREAM_KEY);

	bool streamUrlMissing = !(streamUrl != NULL && streamUrl[0] != '\0');
	bool streamKeyMissing = !(streamKey != NULL && streamKey[0] != '\0');

	QString msg;
	if (!isCustomService && streamUrlMissing && streamKeyMissing) {
		msg = QTStr("Basic.Settings.Stream.MissingUrlAndApiKey");
	} else if (!isCustomService && streamKeyMissing) {
		msg = QTStr("Basic.Settings.Stream.MissingStreamKey");
	} else {
		msg = QTStr("Basic.Settings.Stream.MissingUrl");
	}

	QMessageBox messageBox(parent);
	messageBox.setWindowTitle(QTStr("Basic.Settings.Stream.MissingSettingAlert"));
	messageBox.setText(msg);

	QPushButton *cancel;
	QPushButton *settings;

#ifdef __APPLE__
#define ACCEPT_BUTTON QMessageBox::AcceptRole
#define REJECT_BUTTON QMessageBox::ResetRole
#else
#define ACCEPT_BUTTON QMessageBox::NoRole
#define REJECT_BUTTON QMessageBox::NoRole
#endif
	settings = messageBox.addButton(QTStr("Basic.Settings.Stream.StreamSettingsWarning"), ACCEPT_BUTTON);
	cancel = messageBox.addButton(QTStr("Cancel"), REJECT_BUTTON);

	messageBox.setDefaultButton(settings);
	messageBox.setEscapeButton(cancel);

	messageBox.setIcon(QMessageBox::Warning);
	messageBox.exec();

	if (messageBox.clickedButton() == settings) {
		return StreamSettingsAction::OpenSettings;
	}
	if (messageBox.clickedButton() == cancel) {
		return StreamSettingsAction::Cancel;
	}

	return StreamSettingsAction::ContinueStream;
}
