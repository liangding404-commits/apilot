#include "selfdrive/ui/qt/offroad/settings.h"

#include <cassert>
#include <cmath>
#include <string>

#include <QDebug>

#ifndef QCOM
#include "selfdrive/ui/qt/offroad/networking.h"
#endif

#ifdef ENABLE_MAPS
#include "selfdrive/ui/qt/maps/map_settings.h"
#endif

#include "selfdrive/common/params.h"
#include "selfdrive/common/watchdog.h"
#include "selfdrive/common/util.h"
#include "selfdrive/hardware/hw.h"
#include "selfdrive/ui/qt/widgets/controls.h"
#include "selfdrive/ui/qt/widgets/input.h"
#include "selfdrive/ui/qt/widgets/scrollview.h"
#include "selfdrive/ui/qt/widgets/ssh_keys.h"
#include "selfdrive/ui/qt/widgets/toggle.h"
#include "selfdrive/ui/ui.h"
#include "selfdrive/ui/qt/util.h"
#include "selfdrive/ui/qt/qt_window.h"
#include "selfdrive/ui/qt/widgets/input.h"

#include <QComboBox>
#include <QAbstractItemView>
#include <QScroller>
#include <QListView>
#include <QListWidget>

#include <QProcess> // opkr
#include <QDateTime> // opkr
#include <QTimer> // opkr
#include <QFileInfo> // opkr

TogglesPanel::TogglesPanel(SettingsWindow *parent) : ListWidget(parent) {
  // param, title, desc, icon, confirm
  std::vector<std::tuple<QString, QString, QString, QString>> toggle_defs{
    {
      "OpenpilotEnabledToggle",
      tr("Enable openpilot"),
      tr("Use the openpilot system for adaptive cruise control and lane keep driver assistance. Your attention is required at all times to use this feature. Changing this setting takes effect when the car is powered off."),
      "../assets/offroad/icon_openpilot.png",
    },
    {
      "ExperimentalMode",
      tr("Experimental Mode"),
      "",
      "../assets/img_experimental_white.svg",
    },
    {
      "ExperimentalLongitudinalEnabled",
      tr("openpilot Longitudinal Control (Alpha)"),
      QString("<b>%1</b><br><br>%2")
      .arg(tr("WARNING: openpilot longitudinal control is in alpha for this car and will disable Automatic Emergency Braking (AEB)."))
      .arg(tr("On this car, openpilot defaults to the car's built-in ACC instead of openpilot's longitudinal control. Enable this to switch to openpilot longitudinal control. Enabling Experimental mode is recommended when enabling openpilot longitudinal control alpha.")),
      "../assets/offroad/icon_speed_limit.png",
    },
    {
      "SccConnectedBus2",
      "SCC Module connected BUS2",
      "",
      "../assets/offroad/icon_warning.png",
    },
    {
      "EnableRadarTracks",
      "EnableRadarTracks",
      "Using RadarTracks instead of SCC data. SANTAFE2022HEV",
      "../assets/offroad/icon_warning.png",
    },
    {
      "IsLdwEnabled",
      tr("Enable Lane Departure Warnings"),
      tr("Receive alerts to steer back into the lane when your vehicle drifts over a detected lane line without a turn signal activated while driving over 31 mph (50 km/h)."),
      "../assets/offroad/icon_warning.png",
    },
    {
      "IsMetric",
      tr("Use Metric System"),
      tr("Display speed in km/h instead of mph."),
      "../assets/offroad/icon_metric.png",
    },
    {
      "RecordFront",
      tr("Record and Upload Driver Camera"),
      tr("Upload data from the driver facing camera and help improve the driver monitoring algorithm."),
      "../assets/offroad/icon_monitoring.png",
    },
    {
      "DisengageOnAccelerator",
      tr("Disengage on Accelerator Pedal"),
      tr("When enabled, pressing the accelerator pedal will disengage openpilot."),
      "../assets/offroad/icon_disengage_on_accelerator.svg",
    },
#ifdef ENABLE_MAPS
    {
      "NavSettingTime24h",
      tr("Show ETA in 24h Format"),
      tr("Use 24h format instead of am/pm"),
      "../assets/offroad/icon_metric.png",
    },
    {
      "NavSettingLeftSide",
      tr("Show Map on Left Side of UI"),
      tr("Show map on left side when in split screen view."),
      "../assets/offroad/icon_road.png",
    },
#endif
  };

  for (auto &[param, title, desc, icon] : toggle_defs) {
    auto toggle = new ParamControl(param, title, desc, icon, this);

    bool locked = false;// params.getBool((param + "Lock").toStdString());
    toggle->setEnabled(!locked);

    addItem(toggle);
    toggles[param.toStdString()] = toggle;
  }

  // Toggles with confirmation dialogs
  toggles["ExperimentalMode"]->setActiveIcon("../assets/img_experimental.svg");
  toggles["ExperimentalMode"]->setConfirmation(true, true);
  toggles["ExperimentalLongitudinalEnabled"]->setConfirmation(true, false);

  connect(toggles["ExperimentalLongitudinalEnabled"], &ToggleControl::toggleFlipped, [=]() {
    updateToggles();
  });
}

void TogglesPanel::expandToggleDescription(const QString &param) {
  toggles[param.toStdString()]->showDescription();
}

void TogglesPanel::showEvent(QShowEvent *event) {
  updateToggles();
}

void TogglesPanel::updateToggles() {
  auto e2e_toggle = toggles["ExperimentalMode"];
  auto op_long_toggle = toggles["ExperimentalLongitudinalEnabled"];
  const QString e2e_description = QString("%1<br>"
                                          "<h4>%2</h4><br>"
                                          "%3<br>"
                                          "<h4>%4</h4><br>"
                                          "%5")
                                  .arg(tr("openpilot defaults to driving in <b>chill mode</b>. Experimental mode enables <b>alpha-level features</b> that aren't ready for chill mode. Experimental features are listed below:"))
                                  .arg(tr("🌮 End-to-End Longitudinal Control 🌮"))
                                  .arg(tr("Let the driving model control the gas and brakes. openpilot will drive as it thinks a human would, including stopping for red lights and stop signs. "
                                       "Since the driving model decides the speed to drive, the set speed will only act as an upper bound. This is an alpha quality feature; mistakes should be expected."))
                                  .arg(tr("New Driving Visualization"))
                                  .arg(tr("The driving visualization will transition to the road-facing wide-angle camera at low speeds to better show some turns. The Experimental mode logo will also be shown in the top right corner."));

  auto cp_bytes = params.get("CarParamsPersistent");
  if (!cp_bytes.empty()) {
    AlignedBuffer aligned_buf;
    capnp::FlatArrayMessageReader cmsg(aligned_buf.align(cp_bytes.data(), cp_bytes.size()));
    cereal::CarParams::Reader CP = cmsg.getRoot<cereal::CarParams>();

    if (!CP.getExperimentalLongitudinalAvailable()) {
      params.remove("ExperimentalLongitudinalEnabled");
    }
    op_long_toggle->setVisible(CP.getExperimentalLongitudinalAvailable());

    const bool op_long = CP.getOpenpilotLongitudinalControl() && !CP.getExperimentalLongitudinalAvailable();
    const bool exp_long_enabled = CP.getExperimentalLongitudinalAvailable() && params.getBool("ExperimentalLongitudinalEnabled");
    if (op_long || exp_long_enabled) {
      // normal description and toggle
      e2e_toggle->setEnabled(true);
      e2e_toggle->setDescription(e2e_description);
    } else {
      // no long for now
      e2e_toggle->setEnabled(false);
      params.remove("ExperimentalMode");

      const QString no_long = tr("Experimental mode is currently unavailable on this car, since the car's stock ACC is used for longitudinal control.");
      const QString exp_long = tr("Enable experimental longitudinal control to allow experimental mode.");
      e2e_toggle->setDescription("<b>" + (CP.getExperimentalLongitudinalAvailable() ? exp_long : no_long) + "</b><br><br>" + e2e_description);
    }

    e2e_toggle->refresh();
  } else {
    e2e_toggle->setDescription(e2e_description);
    op_long_toggle->setVisible(true);
  }
}

DevicePanel::DevicePanel(SettingsWindow *parent) : ListWidget(parent) {
  setSpacing(50);
  addItem(new LabelControl(tr("Dongle ID"), getDongleId().value_or(tr("N/A"))));
  addItem(new LabelControl(tr("Serial"), params.get("HardwareSerial").c_str()));

  QHBoxLayout *reset_layout = new QHBoxLayout();
  reset_layout->setSpacing(30);

  // reset calibration button
  QPushButton *restart_openpilot_btn = new QPushButton(tr("Soft restart"));
  restart_openpilot_btn->setStyleSheet("height: 120px;border-radius: 15px;background-color: #393939;");
  reset_layout->addWidget(restart_openpilot_btn);
  QObject::connect(restart_openpilot_btn, &QPushButton::released, [=]() {
    emit closeSettings();
    QTimer::singleShot(1000, []() {
      Params().putBool("SoftRestartTriggered", true);
    });
  });

  // reset calibration button
  QPushButton *reset_calib_btn = new QPushButton(tr("Reset Calibration"));
  reset_calib_btn->setStyleSheet("height: 120px;border-radius: 15px;background-color: #393939;");
  reset_layout->addWidget(reset_calib_btn);
  QObject::connect(reset_calib_btn, &QPushButton::released, [=]() {
    if (ConfirmationDialog::confirm(tr("Are you sure you want to reset calibration and live params?"), tr("Reset"), this)) {
      Params().remove("CalibrationParams");
      Params().remove("LiveParameters");
      emit closeSettings();
      QTimer::singleShot(1000, []() {
        Params().putBool("SoftRestartTriggered", true);
      });
    }
  });

  addItem(reset_layout);

  // offroad-only buttons

  auto dcamBtn = new ButtonControl(tr("Driver Camera"), tr("PREVIEW"),
                                   tr("Preview the driver facing camera to ensure that driver monitoring has good visibility. (vehicle must be off)"));
  connect(dcamBtn, &ButtonControl::clicked, [=]() { emit showDriverView(); });
  addItem(dcamBtn);

  auto resetCalibBtn = new ButtonControl(tr("Reset Calibration"), tr("RESET"), "");
  connect(resetCalibBtn, &ButtonControl::showDescriptionEvent, this, &DevicePanel::updateCalibDescription);
  connect(resetCalibBtn, &ButtonControl::clicked, [&]() {
    if (ConfirmationDialog::confirm(tr("Are you sure you want to reset calibration?"), tr("Reset"), this)) {
      params.remove("CalibrationParams");
      params.remove("LiveTorqueParameters");
    }
  });
  addItem(resetCalibBtn);

  if (!params.getBool("Passive")) {
    auto retrainingBtn = new ButtonControl(tr("Review Training Guide"), tr("REVIEW"), tr("Review the rules, features, and limitations of openpilot"));
    connect(retrainingBtn, &ButtonControl::clicked, [=]() {
      if (ConfirmationDialog::confirm(tr("Are you sure you want to review the training guide?"), tr("Review"), this)) {
        emit reviewTrainingGuide();
      }
    });
    addItem(retrainingBtn);
  }

  if (Hardware::TICI()) {
    auto regulatoryBtn = new ButtonControl(tr("Regulatory"), tr("VIEW"), "");
    connect(regulatoryBtn, &ButtonControl::clicked, [=]() {
      const std::string txt = util::read_file("../assets/offroad/fcc.html");
      ConfirmationDialog::rich(QString::fromStdString(txt), this);
    });
    addItem(regulatoryBtn);
  }

  auto translateBtn = new ButtonControl(tr("Change Language"), tr("CHANGE"), "");
  connect(translateBtn, &ButtonControl::clicked, [=]() {
    QMap<QString, QString> langs = getSupportedLanguages();
    QString selection = MultiOptionDialog::getSelection(tr("Select a language"), langs.keys(), langs.key(uiState()->language), this);
    if (!selection.isEmpty()) {
      // put language setting, exit Qt UI, and trigger fast restart
      Params().put("LanguageSetting", langs[selection].toStdString());
      qApp->exit(18);
      watchdog_kick();
    }
  });
  addItem(translateBtn);

  QObject::connect(uiState(), &UIState::offroadTransition, [=](bool offroad) {
    for (auto btn : findChildren<ButtonControl *>()) {
        //btn->setEnabled(offroad);
        btn->setEnabled(true);
    }
  });

  // power buttons
  QHBoxLayout *power_layout = new QHBoxLayout();
  power_layout->setSpacing(30);

  QPushButton *reboot_btn = new QPushButton(tr("Reboot"));
  reboot_btn->setObjectName("reboot_btn");
  power_layout->addWidget(reboot_btn);
  QObject::connect(reboot_btn, &QPushButton::clicked, this, &DevicePanel::reboot);

  QPushButton *rebuild_btn = new QPushButton(tr("Rebuild"));
  rebuild_btn->setObjectName("rebuild_btn");
  power_layout->addWidget(rebuild_btn);
  QObject::connect(rebuild_btn, &QPushButton::clicked, [=]() {

    if (ConfirmationDialog::confirm(tr("Are you sure you want to rebuild?"), tr("Reset"), this)) {
      std::system("cd /data/openpilot && scons -c");
      std::system("rm /data/openpilot/.sconsign.dblite");
      std::system("rm /data/openpilot/prebuilt");
      std::system("rm -rf /tmp/scons_cache");
      if (Hardware::TICI())
        std::system("sudo reboot");
      else
        std::system("reboot");
    }
  });

  QPushButton *poweroff_btn = new QPushButton(tr("Power Off"));
  poweroff_btn->setObjectName("poweroff_btn");
  power_layout->addWidget(poweroff_btn);
  QObject::connect(poweroff_btn, &QPushButton::clicked, this, &DevicePanel::poweroff);

  if (!Hardware::PC()) {
    connect(uiState(), &UIState::offroadTransition, poweroff_btn, &QPushButton::setVisible);
  }

  setStyleSheet(R"(
    #reboot_btn { height: 120px; border-radius: 15px; background-color: #393939; }
    #reboot_btn:pressed { background-color: #4a4a4a; }
    #rebuild_btn { height: 120px; border-radius: 15px; background-color: #393939; }
    #rebuild_btn:pressed { background-color: #4a4a4a; }
    #poweroff_btn { height: 120px; border-radius: 15px; background-color: #E22C2C; }
    #poweroff_btn:pressed { background-color: #FF2424; }
  )");
  addItem(power_layout);
}

void DevicePanel::updateCalibDescription() {
  QString desc =
      tr("openpilot requires the device to be mounted within 4° left or right and "
         "within 5° up or 8° down. openpilot is continuously calibrating, resetting is rarely required.");
  std::string calib_bytes = Params().get("CalibrationParams");
  if (!calib_bytes.empty()) {
    try {
      AlignedBuffer aligned_buf;
      capnp::FlatArrayMessageReader cmsg(aligned_buf.align(calib_bytes.data(), calib_bytes.size()));
      auto calib = cmsg.getRoot<cereal::Event>().getLiveCalibration();
      if (calib.getCalStatus() != 0) {
        double pitch = calib.getRpyCalib()[1] * (180 / M_PI);
        double yaw = calib.getRpyCalib()[2] * (180 / M_PI);
        desc += tr(" Your device is pointed %1° %2 and %3° %4.")
                    .arg(QString::number(std::abs(pitch), 'g', 1), pitch > 0 ? tr("down") : tr("up"),
                         QString::number(std::abs(yaw), 'g', 1), yaw > 0 ? tr("left") : tr("right"));
      }
    } catch (kj::Exception) {
      qInfo() << "invalid CalibrationParams";
    }
  }
  qobject_cast<ButtonControl *>(sender())->setDescription(desc);
}

void DevicePanel::reboot() {
  if (!uiState()->engaged()) {
    if (ConfirmationDialog::confirm(tr("Are you sure you want to reboot?"), tr("Reboot"), this)) {
      // Check engaged again in case it changed while the dialog was open
      if (!uiState()->engaged()) {
        Params().putBool("DoReboot", true);
      }
    }
  } else {
    ConfirmationDialog::alert(tr("Disengage to Reboot"), this);
  }
}

void DevicePanel::poweroff() {
  if (!uiState()->engaged()) {
    if (ConfirmationDialog::confirm(tr("Are you sure you want to power off?"), tr("Power Off"), this)) {
      // Check engaged again in case it changed while the dialog was open
      if (!uiState()->engaged()) {
        Params().putBool("DoShutdown", true);
      }
    }
  } else {
    ConfirmationDialog::alert(tr("Disengage to Power Off"), this);
  }
}

C2NetworkPanel::C2NetworkPanel(QWidget *parent) : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->setContentsMargins(50, 0, 50, 0);

  ListWidget *list = new ListWidget();
  list->setSpacing(30);
  // wifi + tethering buttons
#ifdef QCOM
  auto wifiBtn = new ButtonControl("Wi-Fi Settings", "OPEN");
  QObject::connect(wifiBtn, &ButtonControl::clicked, [=]() { HardwareEon::launch_wifi(); });
  list->addItem(wifiBtn);

  auto tetheringBtn = new ButtonControl("Tethering Settings", "OPEN");
  QObject::connect(tetheringBtn, &ButtonControl::clicked, [=]() { HardwareEon::launch_tethering(); });
  list->addItem(tetheringBtn);
#endif
  ipaddress = new LabelControl("IP Address", "");
  list->addItem(ipaddress);

  // SSH key management
  list->addItem(new SshToggle());
  list->addItem(new SshControl());
  layout->addWidget(list);
  layout->addStretch(1);
}

void C2NetworkPanel::showEvent(QShowEvent *event) {
  ipaddress->setText(getIPAddress());
}

QString C2NetworkPanel::getIPAddress() {
  std::string result = util::check_output("ifconfig wlan0");
  if (result.empty()) return "";

  const std::string inetaddrr = "inet addr:";
  std::string::size_type begin = result.find(inetaddrr);
  if (begin == std::string::npos) return "";

  begin += inetaddrr.length();
  std::string::size_type end = result.find(' ', begin);
  if (end == std::string::npos) return "";

  return result.substr(begin, end - begin).c_str();
}

QWidget *network_panel(QWidget *parent) {
#ifdef QCOM
  return new C2NetworkPanel(parent);
#else
  return new Networking(parent);
#endif
}

static QStringList get_list(const char* path)
{
  QStringList stringList;
  QFile textFile(path);
  if(textFile.open(QIODevice::ReadOnly))
  {
      QTextStream textStream(&textFile);
      while (true)
      {
        QString line = textStream.readLine();
        if (line.isNull())
            break;
        else
            stringList.append(line);
      }
  }

  return stringList;
}

void SettingsWindow::showEvent(QShowEvent *event) {
  setCurrentPanel(0);
}

void SettingsWindow::setCurrentPanel(int index, const QString &param) {
  panel_widget->setCurrentIndex(index);
  nav_btns->buttons()[index]->setChecked(true);
  if (!param.isEmpty()) {
    emit expandToggleDescription(param);
  }
}

SettingsWindow::SettingsWindow(QWidget *parent) : QFrame(parent) {

  // setup two main layouts
  sidebar_widget = new QWidget;
  QVBoxLayout *sidebar_layout = new QVBoxLayout(sidebar_widget);
  sidebar_layout->setMargin(0);
  panel_widget = new QStackedWidget();
  panel_widget->setStyleSheet(R"(
    border-radius: 30px;
    background-color: #292929;
  )");

  // close button
  QPushButton *close_btn = new QPushButton(tr("← Back"));
  close_btn->setStyleSheet(R"(
    QPushButton {
      font-size: 50px;
      font-weight: bold;
      margin: 0px;
      padding: 15px;
      border-width: 0;
      border-radius: 30px;
      color: #dddddd;
      background-color: #444444;
    }
    QPushButton:pressed {
      background-color: #3B3B3B;
    }
  )");
  close_btn->setFixedSize(300, 110);
  sidebar_layout->addSpacing(10);
  sidebar_layout->addWidget(close_btn, 0, Qt::AlignRight);
  sidebar_layout->addSpacing(10);
  QObject::connect(close_btn, &QPushButton::clicked, this, &SettingsWindow::closeSettings);

  // setup panels
  DevicePanel *device = new DevicePanel(this);
  QObject::connect(device, &DevicePanel::reviewTrainingGuide, this, &SettingsWindow::reviewTrainingGuide);
  QObject::connect(device, &DevicePanel::showDriverView, this, &SettingsWindow::showDriverView);
  QObject::connect(device, &DevicePanel::closeSettings, this, &SettingsWindow::closeSettings);
  TogglesPanel *toggles = new TogglesPanel(this);
  QObject::connect(this, &SettingsWindow::expandToggleDescription, toggles, &TogglesPanel::expandToggleDescription);

  QList<QPair<QString, QWidget *>> panels = {
    {tr("Device"), device},
#ifdef QCOM
    {tr("Network"), new C2NetworkPanel(this)},
#else
    {tr("Network"), new Networking(this)},
#endif
    {tr("Toggles"), toggles},
    {tr("Software"), new SoftwarePanel(this)},
    {tr("Cruise"), new CruisePanel(this)},
    {tr("Tuning"), new TuningPanel(this)},
    {tr("ETC"), new CommunityPanel(this)},
  };

#ifdef ENABLE_MAPS
  //auto map_panel = new MapPanel(this);
  //panels.push_back({tr("Navigation"), map_panel});
  //QObject::connect(map_panel, &MapPanel::closeSettings, this, &SettingsWindow::closeSettings);
#endif

  const int padding = panels.size() > 3 ? 25 : 35;

  nav_btns = new QButtonGroup(this);
  for (auto &[name, panel] : panels) {
    QPushButton *btn = new QPushButton(name);
    btn->setCheckable(true);
    btn->setChecked(nav_btns->buttons().size() == 0);
    btn->setStyleSheet(QString(R"(
      QPushButton {
        color: grey;
        border: none;
        background: none;
        font-size: 55px;
        font-weight: 500;
        padding-top: %1px;
        padding-bottom: %1px;
      }
      QPushButton:checked {
        color: white;
      }
      QPushButton:pressed {
        color: #ADADAD;
      }
    )").arg(padding));

    nav_btns->addButton(btn);
    sidebar_layout->addWidget(btn, 0, Qt::AlignRight);

    const int lr_margin = name != tr("Network") ? 50 : 0;  // Network panel handles its own margins
    panel->setContentsMargins(lr_margin, 25, lr_margin, 25);

    ScrollView *panel_frame = new ScrollView(panel, this);
    panel_widget->addWidget(panel_frame);

    QObject::connect(btn, &QPushButton::clicked, [=, w = panel_frame]() {
      btn->setChecked(true);
      panel_widget->setCurrentWidget(w);
    });
  }
  sidebar_layout->setContentsMargins(5, 50, 10, 50);

  // main settings layout, sidebar + main panel
  QHBoxLayout *main_layout = new QHBoxLayout(this);

  sidebar_widget->setFixedWidth(320);
  main_layout->addWidget(sidebar_widget);
  main_layout->addWidget(panel_widget);

  setStyleSheet(R"(
    * {
      color: white;
      font-size: 50px;
    }
    SettingsWindow {
      background-color: black;
    }
  )");
}



/////////////////////////////////////////////////////////////////////////

CommunityPanel::CommunityPanel(QWidget* parent) : QWidget(parent) {

  main_layout = new QStackedLayout(this);

  homeScreen = new QWidget(this);
  QVBoxLayout* vlayout = new QVBoxLayout(homeScreen);
  vlayout->setContentsMargins(0, 20, 0, 20);

  QString selected = QString::fromStdString(Params().get("SelectedCar"));

  QPushButton* selectCarBtn = new QPushButton(selected.length() ? selected : tr("Select your car"));
  selectCarBtn->setObjectName("selectCarBtn");
  //selectCarBtn->setStyleSheet("margin-right: 30px;");
  //selectCarBtn->setFixedSize(350, 100);
  connect(selectCarBtn, &QPushButton::clicked, [=]() { main_layout->setCurrentWidget(selectCar); });

  homeWidget = new QWidget(this);
  QVBoxLayout* toggleLayout = new QVBoxLayout(homeWidget);
  homeWidget->setObjectName("homeWidget");

  ScrollView *scroller = new ScrollView(homeWidget, this);
  scroller->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  main_layout->addWidget(homeScreen);

  selectCar = new SelectCar(this);
  connect(selectCar, &SelectCar::backPress, [=]() { main_layout->setCurrentWidget(homeScreen); });
  connect(selectCar, &SelectCar::selectedCar, [=]() {

     QString selected = QString::fromStdString(Params().get("SelectedCar"));
     selectCarBtn->setText(selected.length() ? selected : tr("Select your car"));
     main_layout->setCurrentWidget(homeScreen);
  });
  main_layout->addWidget(selectCar);
  QHBoxLayout* layoutBtn = new QHBoxLayout(homeWidget);

  layoutBtn->addWidget(selectCarBtn);
  vlayout->addSpacing(10);
  vlayout->addLayout(layoutBtn, 0);
  
  auto tmuxlog_btn = new ButtonControl("Tmux error log", tr("RUN"));
  QObject::connect(tmuxlog_btn, &ButtonControl::clicked, [=]() {
    const std::string txt = util::read_file("/data/tmux_error.log");
    ConfirmationDialog::alert(QString::fromStdString(txt), this);
  });
  vlayout->addWidget(tmuxlog_btn);

  vlayout->addWidget(scroller, 1);

  auto updateBtn = new ButtonControl("Check Update and Apply", "Update");
  QObject::connect(updateBtn, &ButtonControl::clicked, [=]()
  {
      const char* gitcommit = "/data/openpilot/selfdrive/assets/addon/sh/gitcommit.sh";
      const char* gitpull = "/data/openpilot/selfdrive/assets/addon/sh/gitpull.sh";


      std::system(gitcommit);
      std::system("date '+%F %T' > /data/params/d/LastUpdateTime");
      QString desc = "";
      QString commit_local = QString::fromStdString(Params().get("GitCommit").substr(0, 7));
      QString commit_remote = QString::fromStdString(Params().get("GitCommitRemote").substr(0, 7));

      desc += QString("(Local/Remote): %1/%2\n").arg(commit_local, commit_remote);
      if (commit_local == commit_remote) {
          desc += QString("No Update exist.");
      }
      else {
          desc += QString("Update exist.");
      }
      if (ConfirmationDialog::alert(desc, this)) {
          //Params().putBool("OpkrPrebuiltOn", 0);
          std::system("cd /data/openpilot; rm -f prebuilt");
          std::system(gitpull);
      }
  });
  toggleLayout->addWidget(updateBtn);
  toggleLayout->addWidget(new CPrebuiltToggle());

  // 기타 (Community)
  //toggleLayout->addWidget(horizontal_line());
  //toggleLayout->addWidget(new ParamControl("SccConnectedBus2", "SCC배선이 BUS2에 연결됨", "SCC배선을 개조하여 BUS2에 연결된경우 켭니다.", "../assets/offroad/icon_road.png", this));
  toggleLayout->addWidget(new ParamControl("OpkrHotspotOnBoot", "开机自动开启热点", "", "../assets/offroad/icon_shell.png", this));
  toggleLayout->addWidget(new CValueControl("EnableAutoEngage", "自动接管", "0:不使用,1:自动接管/巡航关闭,2:自动接管/巡航开启", "../assets/offroad/icon_shell.png", 0, 2, 1));
  toggleLayout->addWidget(new CValueControl("MixRadarInfo", "混合雷达信息用于SCC雷达", "0:不使用,1:使用", "../assets/offroad/icon_shell.png", 0, 1, 1));

  toggleLayout->addWidget(horizontal_line());
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedCtrl", tr("测速摄像头控制(2)"), "0:不使用, 1:APM, 2:APM+原厂导航, 3:NDA", "../assets/offroad/icon_road.png", 0, 3, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedCtrlMode", "测速摄像头减速模式(1)", "0:传统方式, 1:APILOT方式", ".. / assets / offroad / icon_road.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedCtrlStart", tr("测速摄像头减速开始(22秒)"), "设置开始减速的时间点。数值越大，离摄像头越远开始减速", "../assets/offroad/icon_road.png", 10, 50, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedCtrlEnd", tr("测速摄像头减速结束(6秒)"), "设置完成减速的时间点。数值越大，离摄像头越远完成减速", ".. / assets / offroad / icon_road.png", 3, 20, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedDecelRate", "测速摄像头减速率x0.01m/s^2(80)", "数值越低，从越远处开始减速", ".. / assets / offroad / icon_road.png", 10, 200, 10));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedSafetyFactor", "测速摄像头安全系数(105%)", "", ".. / assets / offroad / icon_road.png", 80, 120, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedBumpDist", "减速带距离(10米)", "", ".. / assets / offroad / icon_road.png", 1, 50, 1));
  toggleLayout->addWidget(new CValueControl("AutoNaviSpeedBumpSpeed", "减速带速度(35公里/小时)", "", ".. / assets / offroad / icon_road.png", 10, 100, 5));
  toggleLayout->addWidget(new CValueControl("LongControlActiveSound", "通知声音 0:关闭,1:一半, 2:开启", "", "../assets/offroad/icon_road.png", 0, 2, 1));
  toggleLayout->addWidget(new ParamControl("CustomMapbox", "自定义MapBox", "访问http://IP地址:8082输入mapbox token后将自动开启。关闭时将重置。", "../assets/offroad/icon_road.png", this));
  toggleLayout->addWidget(new ParamControl("KeepEngage", "保持接管模式", "", "../assets/offroad/icon_shell.png", this));
  toggleLayout->addWidget(new CValueControl("UseLaneLineSpeed", "自动车道模式切换速度(0)", "0: 始终无车道线模式", "../assets/offroad/icon_road.png", 0, 200, 10));
  toggleLayout->addWidget(new CValueControl("PathOffset", "路径偏移", "(-)左, (+)右", "../assets/offroad/icon_road.png", -200, 200, 1));
  toggleLayout->addWidget(new CValueControl("HapticFeedbackWhenSpeedCamera", "触觉反馈功能", "0:不使用,1:振动,2:仪表盘,3:HUD显示", "../assets/offroad/icon_road.png", 0, 3, 1));
  toggleLayout->addWidget(new CValueControl("MaxAngleFrames", "最大角度帧数(89)", "89:默认值, 转向仪表盘出错时使用85~87", "../assets/offroad/icon_road.png", 80, 100, 1));
  toggleLayout->addWidget(new CValueControl("SoftHoldMode", "缓停模式(1)", "0:不使用,1:使用,2:使用SCC(注意:可能会影响侧方车辆)", "../assets/offroad/icon_road.png", 0, 2, 1));
  
  toggleLayout->addWidget(horizontal_line());
  toggleLayout->addWidget(new CValueControl("ShowHudMode", "显示:显示模式", "0:正常,1:APilot,2:底部,3:顶部,4:左侧,5:左下角", "../assets/offroad/icon_shell.png", 0, 5, 1));
 
  toggleLayout->addWidget(horizontal_line());
  toggleLayout->addWidget(new ParamControl("ShowDebugUI", "显示:调试信息", "", "../assets/offroad/icon_shell.png", this));
  toggleLayout->addWidget(new CValueControl("ShowDateTime", "显示:时间信息", "0:不显示,1:时间和日期,2:仅时间,3:仅日期", "../assets/offroad/icon_shell.png", 0, 3, 1));
  toggleLayout->addWidget(new CValueControl("ShowSteerRotate", "显示:方向盘旋转", "0:不显示,1:显示旋转", "../assets/offroad/icon_shell.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathEnd", "显示:路径终点", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", 0, 2, 1));
  toggleLayout->addWidget(new CValueControl("ShowAccelRpm", "显示:加速度表", "0:不显示,1:显示,2:显示加速度+转速", "../assets/offroad/icon_shell.png", 0, 2, 1));
  toggleLayout->addWidget(new CValueControl("ShowTpms", "显示:胎压监测", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowSteerMode", "显示:方向盘显示模式", "0:黑色,1:彩色,2:不显示", "../assets/offroad/icon_shell.png", 0, 2, 1));
  toggleLayout->addWidget(new CValueControl("ShowDeviceState", "显示:设备状态", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowConnInfo", "显示:NDA连接", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowLaneInfo", "显示:车道信息", "-1:不显示, 0:路径, 1:路径+车道, 2:路径+车道+路沿", "../assets/offroad/icon_shell.png", -1, 2, 1));
  toggleLayout->addWidget(new CValueControl("ShowBlindSpot", "显示:盲点信息", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", 0, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowGapInfo", "显示:车距信息", "0:不显示,1:显示", "../assets/offroad/icon_shell.png", -1, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowDmInfo", "显示:DM信息", "0:不显示,1:显示,-1:禁用(需重启)", "../assets/offroad/icon_shell.png", -1, 1, 1));
  toggleLayout->addWidget(new CValueControl("ShowRadarInfo", "显示:雷达信息", "0:不显示,1:显示,2:相对位置,3:停止的车辆", "../assets/offroad/icon_shell.png", 0, 3, 1));
  toggleLayout->addWidget(new CValueControl("ShowPlotMode", "显示:调试图表", "", "../assets/offroad/icon_shell.png", 0, 5, 1));
  
  toggleLayout->addWidget(horizontal_line());
  toggleLayout->addWidget(new CValueControl("ShowZOffset", "显示:路径高度调整(170)", "(+)降低, (-)升高", "../assets/offroad/icon_shell.png", -300, 300, 10));
  toggleLayout->addWidget(new CValueControl("ShowPathModeCruiseOff", "显示:路径模式:巡航关闭", "0:正常,1,2:记录,3,4:^^,5,6:记录,7,8:^^,9,10,11,12:平滑^^", "../assets/offroad/icon_shell.png", 0, 15, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathColorCruiseOff", "显示:路径颜色:巡航关闭", "(+10:描边)0:红色,1:橙色,2:黄色,3:绿色,4:蓝色,5:靛蓝,6:紫色,7:棕色,8:白色,9:黑色", "../assets/offroad/icon_shell.png", 0, 19, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathMode", "显示:路径模式:无车道线", "0:正常,1,2:记录,3,4:^^,5,6:记录,7,8:^^,9,10,11,12:平滑^^", "../assets/offroad/icon_shell.png", 0, 15, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathColor", "显示:路径颜色:无车道线", "(+10:描边)0:红色,1:橙色,2:黄色,3:绿色,4:蓝色,5:靛蓝,6:紫色,7:棕色,8:白色,9:黑色", "../assets/offroad/icon_shell.png", 0, 19, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathModeLane", "显示:路径模式:车道模式", "0:正常,1,2:记录,3,4:^^,5,6:记录,7,8:^^,9,10,11,12:平滑^^", "../assets/offroad/icon_shell.png", 0, 15, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathColorLane", "显示:路径颜色:车道模式", "(+10:描边)0:红色,1:橙色,2:黄色,3:绿色,4:蓝色,5:靛蓝,6:紫色,7:棕色,8:白色,9:黑色", "../assets/offroad/icon_shell.png", 0, 19, 1));
  toggleLayout->addWidget(new CValueControl("ShowPathWidth", "显示:路径宽度比例(100%)", "", "../assets/offroad/icon_shell.png", 10, 200, 10));
}

TuningPanel::TuningPanel(QWidget* parent) : QWidget(parent) {

    main_layout = new QStackedLayout(this);

    homeScreen = new QWidget(this);
    QVBoxLayout* vlayout = new QVBoxLayout(homeScreen);
    vlayout->setContentsMargins(0, 20, 0, 20);

    homeWidget = new QWidget(this);
    QVBoxLayout* toggleLayout = new QVBoxLayout(homeWidget);
    homeWidget->setObjectName("homeWidget");

    ScrollView* scroller = new ScrollView(homeWidget, this);
    scroller->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    main_layout->addWidget(homeScreen);

    vlayout->addWidget(scroller, 1);

    // 调试
    toggleLayout->addWidget(new CValueControl("StopDistance", "停车距离(600厘米)", "设置与前车停止时的距离", "../assets/offroad/icon_road.png", 200, 1000, 50));
    toggleLayout->addWidget(new CValueControl("TrafficStopDistanceAdjust", "红绿灯停车位置调整(200厘米)", "+值靠近停止线，-值远离停止线", "../assets/offroad/icon_road.png", -1000, 1000, 10));
    
    toggleLayout->addWidget(horizontal_line());    
    toggleLayout->addWidget(new CValueControl("LiveSteerRatioApply", "横向控制: 实时转向比例(100)", "出现过度转向时请降低此值", "../assets/offroad/icon_road.png", 50, 110, 1));
    toggleLayout->addWidget(new CValueControl("SteeringRateCost", "横向控制: 转向速率成本(700)", "", "../assets/offroad/icon_road.png", 0, 2000, 10));
    toggleLayout->addWidget(new CValueControl("PathCostApply", "横向控制: 路径成本(100)", "", "../assets/offroad/icon_road.png", 0, 200, 5));
    toggleLayout->addWidget(new CValueControl("LateralAccelCost", "横向控制: 横向加速度成本(0)", "", "../assets/offroad/icon_road.png", 0, 300, 1));
    toggleLayout->addWidget(new CValueControl("LateralMotionCost", "横向控制: 横向运动成本(11)", "", "../assets/offroad/icon_road.png", 0, 50, 1));
    toggleLayout->addWidget(new CValueControl("LateralJerkCost", "横向控制: 横向抖动成本(4)", "", "../assets/offroad/icon_road.png", 0, 50, 1));

    
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("LateralTorqueCustom", "横向控制: 转向力矩自定义(0)", "", "../assets/offroad/icon_road.png", 0, 2, 1));
    toggleLayout->addWidget(new CValueControl("LateralTorqueAccelFactor", "横向控制: 转向力矩加速因子(2500)", "", "../assets/offroad/icon_road.png", 1000, 4000, 10));
    toggleLayout->addWidget(new CValueControl("LateralTorqueFriction", "横向控制: 转向力矩摩擦力(100)", "", "../assets/offroad/icon_road.png", 0, 1000, 10));
    
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("SteerActuatorDelay", "横向控制: 转向执行器延迟(30)", "标准", "../assets/offroad/icon_road.png", 0, 100, 1));
    toggleLayout->addWidget(new CValueControl("SteerDeltaUp", "横向控制: 转向增量上限(3)", "", "../assets/offroad/icon_road.png", 1, 20, 1));
    toggleLayout->addWidget(new CValueControl("SteerDeltaDown", "横向控制: 转向增量下限(7)", "", "../assets/offroad/icon_road.png", 1, 20, 1));
    toggleLayout->addWidget(new CValueControl("SteerRatioApply", "横向控制: 转向比例应用(0x0.1)", "0:不使用", "../assets/offroad/icon_road.png", 0, 300, 2));


    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("JerkStartLimit", "纵向控制: 起步抖动限制(10)x0.1", "起步时的抖动控制", "../assets/offroad/icon_road.png", 1, 50, 1));
    toggleLayout->addWidget(new CValueControl("LongitudinalTuningKpV", "纵向控制: P增益(100)", "(测试用)", "../assets/offroad/icon_road.png", 50, 150, 1));
    toggleLayout->addWidget(new CValueControl("LongitudinalTuningKiV", "纵向控制: I增益(200)", "(测试用)", "../assets/offroad/icon_road.png", 0, 2000, 5));
    toggleLayout->addWidget(new CValueControl("LongitudinalTuningKf", "纵向控制: 前馈增益(200)", "(测试用)", "../assets/offroad/icon_road.png", 0, 200, 1));
    toggleLayout->addWidget(new CValueControl("StartAccelApply", "纵向控制: 起步加速度 2.0x(0%)", "设置从停止到起步时的加速率 0:不使用", "../assets/offroad/icon_road.png", 0, 100, 10));
    toggleLayout->addWidget(new CValueControl("StopAccelApply", "纵向控制: 停车减速度 -2.0x(30%)", "调整停车时的制动压力 0:不使用", "../assets/offroad/icon_road.png", 0, 100, 10));
    
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new ParamControl("ApplyLongDynamicCost", "车距: 动态控制(0)", "加快响应速度以最大程度保持与前车的距离", "../assets/offroad/icon_road.png", this));
    toggleLayout->addWidget(new CValueControl("TFollowSpeedRatio", "车距: 动态车距调整(110%)", "基于速度的动态车距调整", "../assets/offroad/icon_road.png", 100, 300, 5));
    toggleLayout->addWidget(new CValueControl("TFollowGap1", "车距1: 跟车时距(110)x0.01秒", "与前车的第1级跟车距离, 速度x时间", "../assets/offroad/icon_road.png", 90, 300, 5));
    toggleLayout->addWidget(new CValueControl("TFollowGap1", "车距2: 跟车时距(120)x0.01秒", "与前车的第2级跟车距离, 速度x时间", "../assets/offroad/icon_road.png", 90, 300, 5));
    toggleLayout->addWidget(new CValueControl("TFollowGap1", "车距3: 跟车时距(160)x0.01秒", "与前车的第3级跟车距离, 速度x时间", "../assets/offroad/icon_road.png", 90, 300, 5));
    toggleLayout->addWidget(new CValueControl("TFollowGap1", "车距4: 跟车时距(120)x0.01秒", "与前车的第4级跟车距离, 速度x时间", "../assets/offroad/icon_road.png", 90, 300, 5));


    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("TrafficStopMode", "停车: 交通灯停车模式(1)", "0:不使用,1:使用,2:APilot模式", "../assets/offroad/icon_road.png", 0, 2, 1));
    toggleLayout->addWidget(new CValueControl("TrafficStopAccel", "停车: 减速率(80%)", "遇到信号灯时逐渐减速至停止", "../assets/offroad/icon_road.png", 10, 120, 10));
    toggleLayout->addWidget(new CValueControl("ApplyModelDistOrder", "停车: 减速模型(30)", "数值越小越早开始减速并缓慢停止", "../assets/offroad/icon_road.png", 1, 32, 1));
    toggleLayout->addWidget(new CValueControl("TrafficStopAdjustRatio", "停车: 停止线调整比例(90)", "测试用", "../assets/offroad/icon_road.png", 0, 200, 1));
    
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals1", "加速度:0km/h(160)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals2", "加速度:40km/h(120)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals3", "加速度:60km/h(100)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals4", "加速度:80km/h(80)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals5", "加速度:110km/h(70)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));
    toggleLayout->addWidget(new CValueControl("CruiseMaxVals6", "加速度:140km/h(60)", "设置不同速度下的加速度(x0.01m/s^2)", "../assets/offroad/icon_road.png", 1, 250, 5));


    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("AutoCurveSpeedCtrlUse", "转向: 自动控制(1)", "遇到弯道时会降低速度 0:不使用,1:按道路设计标准", "../assets/offroad/icon_road.png", 0, 3, 1));
    toggleLayout->addWidget(new CValueControl("AutoCurveSpeedFactor", "转向: 自动控制比例(100%)", "弯道速度调节(弯道速度调节为3时为170)", "../assets/offroad/icon_road.png", 50, 300, 1));
    toggleLayout->addWidget(new CValueControl("AutoCurveSpeedFactorIn", "转向: 进入弯道时控制比例(10%)", "进入弯道时的速度调节", "../assets/offroad/icon_road.png", 0, 300, 1));
    toggleLayout->addWidget(new CValueControl("AutoTurnControl", "导航辅助(0)", "0:不使用,1:外部导航启用,2:自动变道,3:自动速度控制", "../assets/offroad/icon_road.png", 0, 3, 1));
    toggleLayout->addWidget(new CValueControl("AutoTurnControlSpeedLaneChange", "导航辅助变道速度(60)", "0:不使用,变道速度", "../assets/offroad/icon_road.png", 0, 100, 10));
    toggleLayout->addWidget(new CValueControl("AutoTurnControlSpeedTurn", "导航辅助转弯速度(20)", "0:不使用,转弯速度", "../assets/offroad/icon_road.png", 0, 100, 5));
    toggleLayout->addWidget(new CValueControl("AutoTurnControlTurnEnd", "导航辅助转弯控制时距(3)", "速度x距离", "../assets/offroad/icon_road.png", 0, 30, 1));
    toggleLayout->addWidget(new CValueControl("AutoLaneChangeSpeed", "变道: 速度(30)", "仅在高于此速度时自动变道", "../assets/offroad/icon_road.png", 5, 60, 5));
}
CruisePanel::CruisePanel(QWidget* parent) : QWidget(parent) {

    main_layout = new QStackedLayout(this);

    homeScreen = new QWidget(this);
    QVBoxLayout* vlayout = new QVBoxLayout(homeScreen);
    vlayout->setContentsMargins(0, 20, 0, 20);

    homeWidget = new QWidget(this);
    QVBoxLayout* toggleLayout = new QVBoxLayout(homeWidget);
    homeWidget->setObjectName("homeWidget");

    ScrollView* scroller = new ScrollView(homeWidget, this);
    scroller->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    main_layout->addWidget(homeScreen);

    vlayout->addWidget(scroller, 1);

    // 巡航
    toggleLayout->addWidget(new CValueControl("CruiseControlMode", "巡航: 节能控制(4km/h)", "临时提高设定速度以提高燃油效率", "../assets/offroad/icon_road.png", 0, 10, 1));
    toggleLayout->addWidget(new CValueControl("CruiseOnDist", "巡航: 自动开启距离(0cm)", "当松开油门/刹车时，如果前车距离接近或有警告时自动开启巡航(-值)", "../assets/offroad/icon_road.png", -500, 500, 50));
    toggleLayout->addWidget(new CValueControl("AutoSyncCruiseSpeedMax", "巡航: 自动同步限速(120km/h)", "加速时如果行驶速度超过目标速度，则同步目标速度", "../assets/offroad/icon_road.png", 0, 200, 10));
    toggleLayout->addWidget(new CValueControl("AutoSpeedUptoRoadSpeedLimit", "巡航: 自动加速(100%)", "根据前车速度自动加速至道路限速", "../assets/offroad/icon_road.png", 0, 200, 10));
    toggleLayout->addWidget(new CValueControl("AutoSpeedAdjustWithLeadCar", "巡航: 自动跟随前车速度(+0)", "无效, 将速度设置为前车速度加上偏移值", "../assets/offroad/icon_road.png", 0, 100, 5));
    toggleLayout->addWidget(new CValueControl("InitMyDrivingMode", "驾驶模式: 开机默认(3)", "1:节能,2:安全,3:普通,4:运动(非E2E模式),5:自动", "../assets/offroad/icon_road.png", 1, 5, 1));
    toggleLayout->addWidget(new CValueControl("MyEcoModeFactor", "驾驶模式: 节能模式加速比例(80%)", "节能模式下的加速比例", "../assets/offroad/icon_road.png", 10, 95, 5));
    toggleLayout->addWidget(new CValueControl("MySafeModeFactor", "驾驶模式: 安全模式比例(80%)", "加速/停车距离/减速比例/车距控制比例", "../assets/offroad/icon_road.png", 10, 90, 10));
    toggleLayout->addWidget(new CValueControl("CruiseButtonMode", "按钮: 巡航速度模式", "0:普通,1:用户1,2:用户2,3:用户3,4:用户4", "../assets/offroad/icon_road.png", 0, 4, 1));
    toggleLayout->addWidget(new CValueControl("CruiseSpeedUnit", "按钮: 巡航速度单位", "", "../assets/offroad/icon_road.png", 1, 20, 1));
    toggleLayout->addWidget(new CValueControl("CruiseSpeedMin", "巡航速度: 最低限制(10)", "巡航控制最低速度", "../assets/offroad/icon_road.png", 5, 50, 1));
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new CValueControl("AutoResumeFromGas", "油门巡航开启: 使用", "松开油门踏板时自动开启巡航，60%油门时自动开启", "../assets/offroad/icon_road.png", 0, 2, 1));
    toggleLayout->addWidget(new CValueControl("AutoResumeFromGasSpeed", "油门巡航开启: 速度(30)", "行驶速度超过设定值时开启巡航", "../assets/offroad/icon_road.png", 20, 140, 5));
    toggleLayout->addWidget(new CValueControl("AutoResumeFromGasSpeedMode", "油门巡航开启: 设定速度选项(0)", "0:当前速度,1:之前速度,2:前车速度,3:直行超过60米时使用之前速度", "../assets/offroad/icon_road.png", 0, 3, 1));
    toggleLayout->addWidget(new CValueControl("AutoCancelFromGasMode", "油门巡航关闭: 模式", "速度低于油门巡航开启速度时关闭巡航 1:始终,2:无前车时", "../assets/offroad/icon_road.png", 0, 140, 1));
    toggleLayout->addWidget(horizontal_line());
    toggleLayout->addWidget(new ParamControl("AutoResumeFromBrakeRelease", "刹车巡航开启: 使用", "松开刹车时自动开启巡航", "../assets/offroad/icon_road.png", this));
    toggleLayout->addWidget(new CValueControl("AutoResumeFromBrakeReleaseDist", "刹车巡航开启: 行驶中前车距离(20)", "行驶中，当与前车距离大于设定值时", "../assets/offroad/icon_road.png", 0, 80, 5));
    toggleLayout->addWidget(new ParamControl("AutoResumeFromBrakeReleaseLeadCar", "刹车巡航开启: 停车时前车", "停车时，前车在10米范围内", "../assets/offroad/icon_road.png", this));
    toggleLayout->addWidget(new CValueControl("AutoResumeFromBrakeCarSpeed", "刹车巡航开启: 行驶中速度(40)", "行驶中，当本车速度大于设定值时(无前车)", "../assets/offroad/icon_road.png", 0, 80, 5));
    toggleLayout->addWidget(new ParamControl("AutoResumeFromBrakeReleaseTrafficSign", "刹车巡航开启: 行驶中交通信号", "行驶中，如果检测到交通信号", "../assets/offroad/icon_road.png", this));
}

// ajouatom
CValueControl::CValueControl(const QString& params, const QString& title, const QString& desc, const QString& icon, int min, int max, int unit/*=1*/) : AbstractControl(title, desc, icon)
{

    m_params = params;
    m_min = min;
    m_max = max;
    m_unit = unit;

    label.setAlignment(Qt::AlignVCenter | Qt::AlignRight);
    label.setStyleSheet("color: #e0e879");
    hlayout->addWidget(&label);

    btnminus.setStyleSheet(R"(
    padding: 0;
    border-radius: 50px;
    font-size: 35px;
    font-weight: 500;
    color: #E4E4E4;
    background-color: #393939;
  )");
    btnplus.setStyleSheet(R"(
    padding: 0;
    border-radius: 50px;
    font-size: 35px;
    font-weight: 500;
    color: #E4E4E4;
    background-color: #393939;
  )");
    btnminus.setFixedSize(150, 100);
    btnplus.setFixedSize(150, 100);
    hlayout->addWidget(&btnminus);
    hlayout->addWidget(&btnplus);

    QObject::connect(&btnminus, &QPushButton::released, [=]() {
        auto str = QString::fromStdString(Params().get(m_params.toStdString()));
        int value = str.toInt();
        value = value - m_unit;
        if (value < m_min) {
            value = m_min;
        }
        else {
        }

        //UIScene& scene = uiState()->scene;//QUIState::ui_state.scene;
        //scene.scr.autoFocus = value;
        QString values = QString::number(value);
        Params().put(m_params.toStdString(), values.toStdString());
        refresh();
    });

    QObject::connect(&btnplus, &QPushButton::released, [=]() {
        auto str = QString::fromStdString(Params().get(m_params.toStdString()));
        int value = str.toInt();
        value = value + m_unit;
        if (value > m_max) {
            value = m_max;
        }
        else {
        }

        //UIScene& scene = uiState()->scene;//QUIState::ui_state.scene;
        //scene.scr.autoFocus = value;
        QString values = QString::number(value);
        Params().put(m_params.toStdString(), values.toStdString());
        refresh();
    });
    refresh();
}
TimeZoneSelectCombo::TimeZoneSelectCombo() : AbstractControl("TZ", "", "../assets/offroad/icon_shell.png") 
{
  combobox.setStyleSheet(R"(
    subcontrol-origin: padding;
    subcontrol-position: top left;
    selection-background-color: #111;
    selection-color: yellow;
    color: white;
    background-color: #393939;
    border-style: solid;
    border: 0px solid #1e1e1e;
    border-radius: 0;
    width: 100px;
  )");

  combobox.addItem(tr("Select Your TimeZone"));
  QFile timezonelistfile("/data/openpilot/selfdrive/assets/addon/param/TimeZone");
  if (timezonelistfile.open(QIODevice::ReadOnly)) {
    QTextStream timezonename(&timezonelistfile);
    while (!timezonename.atEnd()) {
      QString line = timezonename.readLine();
      combobox.addItem(line);
    }
    timezonelistfile.close();
  }

  combobox.setFixedWidth(950);

  btn.setStyleSheet(R"(
    padding: 0;
    border-radius: 50px;
    font-size: 35px;
    font-weight: 500;
    color: #E4E4E4;
    background-color: #393939;
  )");

  btn.setFixedSize(150, 100);

  QObject::connect(&btn, &QPushButton::clicked, [=]() {
    if (btn.text() == tr("UNSET")) {
      if (ConfirmationDialog::confirm(tr("Do you want to set default?"), tr("Reboot"), this)) {
        params.put("OPKRTimeZone", "UTC");
        combobox.setCurrentIndex(0);
        refresh();
      }
    }
  });

  //combobox.view()->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

  hlayout->addWidget(&combobox, Qt::AlignLeft);
  hlayout->addWidget(&btn, Qt::AlignRight);

  QObject::connect(&combobox, static_cast<void(QComboBox::*)(int)>(&QComboBox::activated), [=](int index)
  {
    combobox.itemData(combobox.currentIndex());
    QString str = combobox.currentText();
    if (combobox.currentIndex() != 0) {
      if (ConfirmationDialog::confirm(tr("Press OK to set your timezone as") + "\n" + str, tr("Reboot"), this)) {
        params.put("OPKRTimeZone", str.toStdString());
      }
    }
    refresh();
  });
  refresh();
}

void TimeZoneSelectCombo::refresh() {
  QString selected_timezonename = QString::fromStdString(params.get("OPKRTimeZone"));
  int index = combobox.findText(selected_timezonename);
  if (index >= 0) combobox.setCurrentIndex(index);
  if (selected_timezonename.length()) {
    btn.setEnabled(true);
    btn.setText(tr("UNSET"));
  } else {
    btn.setEnabled(false);
    btn.setText(tr("SET"));
  }
}

void CValueControl::refresh()
{
    label.setText(QString::fromStdString(Params().get(m_params.toStdString())));
    btnminus.setText("－");
    btnplus.setText("＋");
}

GitHash::GitHash() : AbstractControl("提交(本地/远程)", "", "") {

    QString lhash = QString::fromStdString(Params().get("GitCommit").substr(0, 10));
    QString rhash = QString::fromStdString(Params().get("GitCommitRemote").substr(0, 10));
    hlayout->addStretch(2);

    local_hash.setText(QString::fromStdString(Params().get("GitCommit").substr(0, 10)));
    remote_hash.setText(QString::fromStdString(Params().get("GitCommitRemote").substr(0, 10)));
    local_hash.setAlignment(Qt::AlignVCenter);
    remote_hash.setAlignment(Qt::AlignVCenter);
    local_hash.setStyleSheet("color: #aaaaaa");
    if (lhash == rhash) {
        remote_hash.setStyleSheet("color: #aaaaaa");
    }
    else {
        remote_hash.setStyleSheet("color: #0099ff");
    }
    hlayout->addWidget(&local_hash);
    hlayout->addWidget(&remote_hash);
}
SelectCar::SelectCar(QWidget* parent): QWidget(parent) {

  QVBoxLayout* main_layout = new QVBoxLayout(this);
  main_layout->setMargin(20);
  main_layout->setSpacing(20);

  // Back button
  QPushButton* back = new QPushButton(tr("Back"));
  back->setObjectName("back_btn");
  back->setFixedSize(500, 100);
  connect(back, &QPushButton::clicked, [=]() { emit backPress(); });
  main_layout->addWidget(back, 0, Qt::AlignLeft);

  QListWidget* list = new QListWidget(this);
  list->setStyleSheet("QListView {padding: 40px; background-color: #393939; border-radius: 15px; height: 140px;} QListView::item{height: 100px}");
  //list->setAttribute(Qt::WA_AcceptTouchEvents, true);
  QScroller::grabGesture(list->viewport(), QScroller::LeftMouseButtonGesture);
  list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

  list->addItem(tr("[ Not selected ]"));

  QStringList items = get_list("/data/params/d/SupportedCars");
  QStringList items_gm = get_list("/data/params/d/SupportedCars_gm");
  list->addItems(items);
  list->addItems(items_gm);
  list->setCurrentRow(0);

  QString selected = QString::fromStdString(Params().get("SelectedCar"));

  int index = 0;
  for(QString item : items) {
    if(selected == item) {
        list->setCurrentRow(index + 1);
        break;
    }
    index++;
  }

  QObject::connect(list, QOverload<QListWidgetItem*>::of(&QListWidget::itemClicked),
    [=](QListWidgetItem* item){

    if(list->currentRow() == 0)
        Params().remove("SelectedCar");
    else
        Params().put("SelectedCar", list->currentItem()->text().toStdString());

    emit selectedCar();
    });

  main_layout->addWidget(list);
}
