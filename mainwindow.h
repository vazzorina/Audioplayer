#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonValue>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QListWidgetItem>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btn_play_clicked();
    void on_btn_stop_clicked();
    void on_tabWidget_currentChanged(int index);
    void on_slider_sounds_valueChanged(int value);


private:
    Ui::MainWindow *ui;
    QFile *file_json;
    QFile *history_json;
    QMediaPlayer *player;
    QAudioOutput *audio_output;
    void open_json_file(QFile *file, int index);
    void song_play(QListWidgetItem *item);
    void add_song();
    void clear_history();
    void closeEvent(QCloseEvent *event) override;
    void savePlaybackProgress();
    void loadPlaybackProgress();
};
#endif // MAINWINDOW_H
