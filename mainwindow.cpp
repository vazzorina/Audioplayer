#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonObject>
#include <QLabel>
#include <QDir>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Аудиоплеер");
    file_json = new QFile("C:\\my-programs\\cpp-programms\\visual_prog\\lab3_audioplayer\\audioplayer\\music.json");
    history_json = new QFile("C:\\my-programs\\cpp-programms\\visual_prog\\lab3_audioplayer\\audioplayer\\history.json");
    open_json_file(file_json, 0);
    player = new QMediaPlayer(this);
    audio_output = new QAudioOutput(this);
    player->setAudioOutput(audio_output);
    audio_output->setVolume(0.5);
    connect(ui->list_of_music, &QListWidget::itemClicked, this, [=](){ song_play(ui->list_of_music->currentItem()); });
    connect(ui->action_add_song, &QAction::triggered, this, &MainWindow::add_song);
    connect(ui->action_clear_history, &QAction::triggered, this, &MainWindow::clear_history);
    QTimer::singleShot(500, this, &MainWindow::loadPlaybackProgress);
}

MainWindow::~MainWindow() {
    delete player;
    delete audio_output;
    delete ui;
}

void MainWindow::open_json_file(QFile *file, int index) {
    if(index == 0) ui->list_of_music->clear();
    else if (index == 1) ui->list_of_history->clear();
    if (!file->open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть music.json!");
        return;
    }

    QByteArray data = file->readAll();
    file->close();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат JSON");
    }

    QJsonObject root = doc.object();
    QJsonArray musics = root["musics"].toArray();

    for (const QJsonValue &value : musics) {
        QJsonObject song = value.toObject();
        QString song_index = song["index"].toString();
        QString title = song["title"].toString();
        QString path = song["path"].toString();

        QWidget *item_widget = new QWidget;
        QVBoxLayout *v_layuot_item = new QVBoxLayout(item_widget);


        QLabel *label_title = new QLabel(title);
        QLabel *label_path = new QLabel(path);
        QLabel *label_index = new QLabel(song_index);
        QFont titleFont;
        titleFont.setBold(true);     // жирный
        titleFont.setPointSize(12);
        label_title->setFont(titleFont);
        QFont pathFont;
        pathFont.setItalic(true);    // курсив
        pathFont.setPointSize(9);
        label_path->setFont(pathFont);

        v_layuot_item->addWidget(label_title);
        v_layuot_item->addWidget(label_path);
        v_layuot_item->addWidget(label_index);
        v_layuot_item->setContentsMargins(10, 10, 20, 10);
        item_widget->setLayout(v_layuot_item);
        if (index == 0) {
            QListWidgetItem *item = new QListWidgetItem(ui->list_of_music);
            item->setData(Qt::UserRole, path);
            item->setSizeHint(item_widget->sizeHint());
            ui->list_of_music->addItem(item);
            ui->list_of_music->setItemWidget(item, item_widget);
        }
        else if (index == 1) {
            QListWidgetItem *item = new QListWidgetItem(ui->list_of_history);
            item->setData(Qt::UserRole, path);
            item->setSizeHint(item_widget->sizeHint());
            ui->list_of_history->addItem(item);
            ui->list_of_history->setItemWidget(item, item_widget);
        }
    }
}

void MainWindow::add_song() {
    QString filename = QFileDialog::getOpenFileName(this,
                                                    "Открытие файла",
                                                    QDir::homePath(),
                                                    "Аудио-файлы (*.mp3 *.wav);");
    if (filename.isEmpty()) {
        return;
    }

    QFileInfo fileInfo(filename);
    QString title = fileInfo.baseName();
    QString path = filename;
    path = QDir::toNativeSeparators(path); // Приводим к правильным слешам

    if (!file_json->open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения");
        return;
    }

    QByteArray data = file_json->readAll();
    file_json->close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "Ошибка", "Ошибка парсинга JSON:" + parseError.errorString());
        doc = QJsonDocument();
    }

    QJsonObject root;
    QJsonArray musics;

    if (doc.isObject()) {
        root = doc.object();
        if (root.contains("musics")) {
            musics = root["musics"].toArray();
        }
    } else {
        root = QJsonObject();
    }

    bool alreadyExists = false;
    for (const QJsonValue &value : musics) {
        QJsonObject song = value.toObject();
        QString existingPath = song["path"].toString();
        if (existingPath == path) {
            alreadyExists = true;
            break;
        }
    }

    if (!alreadyExists) {
        QJsonObject newSong;
        newSong["index"] = musics.size();
        newSong["title"] = title;
        newSong["path"] = path;
        musics.append(newSong);
        root["musics"] = musics;

        if (!file_json->open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
            return;
        }

        QJsonDocument newDoc(root);
        file_json->write(newDoc.toJson(QJsonDocument::Indented));
        file_json->close();
        QMessageBox::information(this, "Песня добавлена", "Title: " + title + "\nPath: " + path);
    } else {
        QMessageBox::warning(this, "Ошибка", "Песня уже есть в списке!");
    }

    open_json_file(file_json, 0);
}

void MainWindow::song_play(QListWidgetItem *item) {
    QString path = item->data(Qt::UserRole).toString();
    QUrl url = QUrl::fromLocalFile(path);
    player->stop();
    player->setSource(url);
    savePlaybackProgress();
}

void MainWindow::on_btn_play_clicked()
{
    player->play();
    QString path = player->source().toString();
    QFileInfo fileInfo(path);
    QString title = fileInfo.baseName();
    path = QDir::toNativeSeparators(path); // Приводим к правильным слешам

    if (!history_json->open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения");
        return;
    }

    QByteArray data = history_json->readAll();
    history_json->close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "Ошибка", "Ошибка парсинга JSON:" + parseError.errorString());
        doc = QJsonDocument();
    }

    QJsonObject root;
    QJsonArray musics;

    if (doc.isObject()) {
        root = doc.object();
        if (root.contains("musics")) {
            musics = root["musics"].toArray();
        }
    } else {
        root = QJsonObject();
    }

    QJsonObject newSong;
    newSong["title"] = title;
    newSong["path"] = path;
    musics.append(newSong);
    root["musics"] = musics;

    if (!history_json->open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
        return;
    }

    QJsonDocument newDoc(root);
    history_json->write(newDoc.toJson(QJsonDocument::Indented));
    history_json->close();

    open_json_file(history_json, 1);
}


void MainWindow::on_btn_stop_clicked()
{
    player->pause();
}


void MainWindow::on_tabWidget_currentChanged(int index)
{
    if(index == 1)
    {
        open_json_file(history_json, 1);
    }
}

void MainWindow::clear_history() {
    if (!history_json->open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения");
        return;
    }

    QByteArray data = history_json->readAll();
    history_json->close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "Ошибка", "Ошибка парсинга JSON:" + parseError.errorString());
        return;
    }

    QJsonObject root = doc.object();
    root["musics"] = QJsonArray();

    QJsonDocument newDoc(root);
    if (!history_json->open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
        return;
    }
    history_json->write(newDoc.toJson(QJsonDocument::Indented));
    history_json->close();


    QFile progressFile("C:\\my-programs\\cpp-programms\\visual_prog\\lab3_audioplayer\\audioplayer\\progress.json");
    if (progressFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        // Создаем пустой JSON объект
        QJsonObject emptyProgress;
        emptyProgress["lastPlayedTrackIndex"] = -1;
        emptyProgress["lastPlayedTrackPath"] = "";
        emptyProgress["lastPlaybackPosition"] = 0;
        emptyProgress["lastPlaybackVolume"] = 0.5;

        QJsonDocument emptyDoc(emptyProgress);
        progressFile.write(emptyDoc.toJson(QJsonDocument::Indented));
        progressFile.close();
    }
    history_json->write(newDoc.toJson(QJsonDocument::Indented));
    history_json->close();

    open_json_file(history_json, 1);
}

void MainWindow::savePlaybackProgress()
{
    if (!player->source().isEmpty() && player->playbackState() != QMediaPlayer::StoppedState) {
        QString currentTrackPath = player->source().toLocalFile();
        int currentIndex = -1;

        for (int i = 0; i < ui->list_of_music->count(); ++i) {
            QListWidgetItem *item = ui->list_of_music->item(i);
            QString itemPath = item->data(Qt::UserRole).toString();
            qDebug() << "Item" << i << "path:" << itemPath;

            // Сравниваем пути нормализованно
            if (QFileInfo(itemPath) == QFileInfo(currentTrackPath) ||
                itemPath == currentTrackPath) {
                currentIndex = i;
                qDebug() << "Found matching track at index:" << currentIndex;
                break;
            }
        }

        QJsonObject progress;
        progress["lastPlayedTrackIndex"] = currentIndex;
        progress["lastPlayedTrackPath"] = currentTrackPath;
        progress["lastPlaybackPosition"] = player->position();
        progress["lastPlaybackVolume"] = audio_output->volume();

        QJsonDocument doc(progress);

        QFile progressFile("C:\\my-programs\\cpp-programms\\visual_prog\\lab3_audioplayer\\audioplayer\\progress.json");
        if (progressFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            progressFile.write(doc.toJson(QJsonDocument::Indented));
            progressFile.close();
        }
    }
}

// Функция для загрузки прогресса
void MainWindow::loadPlaybackProgress()
{
    QFile progressFile("C:\\my-programs\\cpp-programms\\visual_prog\\lab3_audioplayer\\audioplayer\\progress.json");
    if (!progressFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QByteArray data = progressFile.readAll();
    progressFile.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return;
    }

    QJsonObject progress = doc.object();
    int lastTrackIndex = progress["lastPlayedTrackIndex"].toInt(-1);
    QString lastTrackPath = progress["lastPlayedTrackPath"].toString();
    qint64 position = progress["lastPlaybackPosition"].toInt();
    double volume = progress["lastPlaybackVolume"].toDouble();

    // Восстанавливаем громкость
    if (volume > 0) {
        audio_output->setVolume(volume);
        ui->slider_sounds->setValue(volume * 100); // раскомментируйте если есть слайдер громкости
    }

    // Находим и выделяем последний воспроизводившийся трек по индексу
    if (lastTrackIndex >= 0 && lastTrackIndex < ui->list_of_music->count()) {
        for (int i = 0; i < ui->list_of_music->count(); ++i) {
            QListWidgetItem *item = ui->list_of_music->item(i);
            QString itemPath = item->data(Qt::UserRole).toString();

            if (QFileInfo(itemPath) == QFileInfo(lastTrackPath) ||
                itemPath == lastTrackPath) {
                ui->list_of_music->setCurrentItem(item);
                QUrl url = QUrl::fromLocalFile(lastTrackPath);
                player->setSource(url);

                // Ждем немного пока источник установится, затем ставим позицию
                QTimer::singleShot(100, this, [this, position]() {
                    player->setPosition(position);

                    QMessageBox::information(this, "Прогресс восстановлен",
                                             QString("Восстановлен прогресс для трека #%1\nПозиция: %2 сек.")
                                                 .arg(ui->list_of_music->currentRow() + 1)
                                                 .arg(position / 1000));
                });
                break;
            }
        }
    }
}

// Обработчик закрытия приложения
void MainWindow::closeEvent(QCloseEvent *event)
{
    savePlaybackProgress();
    event->accept();
}

void MainWindow::on_slider_sounds_valueChanged(int value)
{
    double volume = value / 100.0;
    audio_output->setVolume(volume);
}


