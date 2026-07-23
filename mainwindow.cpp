#include "mainwindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPalette>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScrollBar>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {
constexpr int kDefaultBytesPerRow = 16;
constexpr int kMaximumBytesPerRow = 64;
constexpr int kMaximumPacketLength = 65535;

QString byteToHex(quint8 value)
{
    return QStringLiteral("%1")
        .arg(value, 2, 16, QLatin1Char('0'))
        .toUpper();
}

QString byteToBitPattern(quint8 value)
{
    QString bits;
    bits.reserve(10);
    bits.append(QStringLiteral("0x"));
    for (int bit = 7; bit >= 0; --bit) {
        bits.append((value & static_cast<quint8>(1u << bit)) != 0
                        ? QLatin1Char('1')
                        : QLatin1Char('0'));
    }
    return bits;
}

QString byteToolTip(int byteIndex, quint8 value)
{
    const QString hexOffset = QStringLiteral("%1")
                                  .arg(byteIndex, 4, 16, QLatin1Char('0'))
                                  .toUpper();
    return QStringLiteral("第 %1 个字节（偏移 #%2，0x%3）\n位状态（bit 7 → bit 0）：%4")
        .arg(byteIndex + 1)
        .arg(byteIndex)
        .arg(hexOffset)
        .arg(byteToBitPattern(value));
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_packet(16)
{
    buildUi();
    connectSignals();
    updateIndexRanges();
    rebuildByteTable();
    refreshOutput();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("网络报文组包工具 (Qt 5)"));
    resize(1020, 720);
    setMinimumSize(820, 600);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    auto *lengthGroup = new QGroupBox(QStringLiteral("1. 报文长度"), central);
    auto *lengthLayout = new QHBoxLayout(lengthGroup);
    auto *lengthLabel = new QLabel(QStringLiteral("长度（字节）："), lengthGroup);
    m_lengthSpin = new QSpinBox(lengthGroup);
    m_lengthSpin->setRange(1, kMaximumPacketLength);
    m_lengthSpin->setValue(m_packet.length());
    m_lengthSpin->setAccelerated(true);
    m_lengthSpin->setKeyboardTracking(false);
    m_lengthSpin->setToolTip(QStringLiteral("缩短时截断尾部；增大时新增字节自动填充 00"));
    auto *clearButton = new QPushButton(QStringLiteral("全部清零"), lengthGroup);
    lengthLayout->addWidget(lengthLabel);
    lengthLayout->addWidget(m_lengthSpin);
    lengthLayout->addSpacing(12);
    lengthLayout->addWidget(clearButton);
    lengthLayout->addStretch();

    auto *settingGroup = new QGroupBox(QStringLiteral("2. 设置指定字节或位"), central);
    auto *settingLayout = new QGridLayout(settingGroup);
    settingLayout->setHorizontalSpacing(8);
    settingLayout->setVerticalSpacing(8);

    settingLayout->addWidget(new QLabel(QStringLiteral("字节偏移："), settingGroup), 0, 0);
    m_byteIndexSpin = new QSpinBox(settingGroup);
    m_byteIndexSpin->setPrefix(QStringLiteral("# "));
    settingLayout->addWidget(m_byteIndexSpin, 0, 1);
    settingLayout->addWidget(new QLabel(QStringLiteral("十六进制值："), settingGroup), 0, 2);
    m_byteValueEdit = new QLineEdit(QStringLiteral("00"), settingGroup);
    m_byteValueEdit->setMaximumWidth(100);
    m_byteValueEdit->setMaxLength(4);
    m_byteValueEdit->setPlaceholderText(QStringLiteral("如 0A"));
    m_byteValueEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("(?:0[xX])?[0-9A-Fa-f]{1,2}")),
        m_byteValueEdit));
    settingLayout->addWidget(m_byteValueEdit, 0, 3);
    auto *setByteButton = new QPushButton(QStringLiteral("设置字节"), settingGroup);
    settingLayout->addWidget(setByteButton, 0, 4);

    settingLayout->addWidget(new QLabel(QStringLiteral("字节偏移："), settingGroup), 1, 0);
    m_bitByteIndexSpin = new QSpinBox(settingGroup);
    m_bitByteIndexSpin->setPrefix(QStringLiteral("# "));
    settingLayout->addWidget(m_bitByteIndexSpin, 1, 1);
    settingLayout->addWidget(new QLabel(QStringLiteral("位编号："), settingGroup), 1, 2);
    m_bitIndicesEdit = new QLineEdit(QStringLiteral("0"), settingGroup);
    m_bitIndicesEdit->setMaximumWidth(140);
    m_bitIndicesEdit->setPlaceholderText(QStringLiteral("如 2,3,4 或 2-4"));
    m_bitIndicesEdit->setToolTip(
        QStringLiteral("可输入单个位或多个位，例如 2,3,4、2-4、0 2 7"));
    settingLayout->addWidget(m_bitIndicesEdit, 1, 3);
    m_bitValueCombo = new QComboBox(settingGroup);
    m_bitValueCombo->addItem(QStringLiteral("0（清零）"), false);
    m_bitValueCombo->addItem(QStringLiteral("1（置位）"), true);
    settingLayout->addWidget(m_bitValueCombo, 1, 4);
    auto *setBitButton = new QPushButton(QStringLiteral("批量设置位"), settingGroup);
    settingLayout->addWidget(setBitButton, 1, 5);
    settingLayout->setColumnStretch(6, 1);

    settingLayout->addWidget(new QLabel(QStringLiteral("位字段值（十进制）："), settingGroup), 2, 2);
    m_bitFieldValueSpin = new QSpinBox(settingGroup);
    m_bitFieldValueSpin->setRange(0, 255);
    m_bitFieldValueSpin->setToolTip(
        QStringLiteral("例如选择 bit 4,5,6 时，3 写入为 011，4 写入为 100"));
    settingLayout->addWidget(m_bitFieldValueSpin, 2, 3);
    auto *setBitFieldButton = new QPushButton(QStringLiteral("按数值写入"), settingGroup);
    settingLayout->addWidget(setBitFieldButton, 2, 4, 1, 2);

    auto *bitHint = new QLabel(
        QStringLiteral("位编号可填 2,3,4 或 2-4；按数值写入时，最低编号位对应数值最低位。bit 0 = 0x01，bit 7 = 0x80。"),
        settingGroup);
    bitHint->setStyleSheet(QStringLiteral("color: #5f6368;"));
    settingLayout->addWidget(bitHint, 3, 0, 1, 7);

    auto *tableGroup = new QGroupBox(QStringLiteral("3. 字节表（可直接双击编辑）"), central);
    auto *tableLayout = new QVBoxLayout(tableGroup);
    auto *tableOptionsLayout = new QHBoxLayout();
    tableOptionsLayout->addWidget(new QLabel(QStringLiteral("每行显示："), tableGroup));
    m_bytesPerRowSpin = new QSpinBox(tableGroup);
    m_bytesPerRowSpin->setRange(1, kMaximumBytesPerRow);
    m_bytesPerRowSpin->setValue(kDefaultBytesPerRow);
    m_bytesPerRowSpin->setSuffix(QStringLiteral(" 字节"));
    m_bytesPerRowSpin->setKeyboardTracking(false);
    m_bytesPerRowSpin->setToolTip(QStringLiteral("定义字节表每行显示的字节数（1到64）"));
    tableOptionsLayout->addWidget(m_bytesPerRowSpin);
    tableOptionsLayout->addStretch();
    tableLayout->addLayout(tableOptionsLayout);
    m_byteTable = new QTableWidget(tableGroup);
    m_byteTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_byteTable->verticalHeader()->setDefaultAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_byteTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_byteTable->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_byteTable->setAlternatingRowColors(true);
    m_byteTable->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_byteTable->setToolTip(QStringLiteral("列标题为行内偏移；左侧为该行起始字节偏移"));
    tableLayout->addWidget(m_byteTable);

    auto *outputGroup = new QGroupBox(QStringLiteral("4. 输出报文"), central);
    auto *outputLayout = new QVBoxLayout(outputGroup);
    auto *outputTopLayout = new QHBoxLayout();
    m_outputInfoLabel = new QLabel(outputGroup);
    auto *copyButton = new QPushButton(QStringLiteral("复制报文"), outputGroup);
    outputTopLayout->addWidget(m_outputInfoLabel);
    outputTopLayout->addStretch();
    outputTopLayout->addWidget(copyButton);
    outputLayout->addLayout(outputTopLayout);
    m_outputEdit = new QPlainTextEdit(outputGroup);
    m_outputEdit->setReadOnly(true);
    m_outputEdit->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_outputEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_outputEdit->setMinimumHeight(110);
    outputLayout->addWidget(m_outputEdit);

    mainLayout->addWidget(lengthGroup);
    mainLayout->addWidget(settingGroup);
    mainLayout->addWidget(tableGroup, 1);
    mainLayout->addWidget(outputGroup);

    setCentralWidget(central);
    m_statusLabel = new QLabel(QStringLiteral("就绪"), this);
    statusBar()->addWidget(m_statusLabel, 1);

    connect(clearButton, &QPushButton::clicked, this, [this]() {
        m_packet.clear();
        rebuildByteTable();
        refreshOutput();
        showStatus(QStringLiteral("全部字节已清零"));
    });

    connect(setByteButton, &QPushButton::clicked, this, [this]() {
        quint8 value = 0;
        if (!parseHexByte(m_byteValueEdit->text(), &value)) {
            showStatus(QStringLiteral("请输入 00 到 FF 的十六进制字节值"), true);
            m_byteValueEdit->setFocus();
            m_byteValueEdit->selectAll();
            return;
        }

        const int index = m_byteIndexSpin->value();
        if (!m_packet.setByte(index, value)) {
            showStatus(QStringLiteral("字节偏移超出当前报文范围"), true);
            return;
        }
        m_byteValueEdit->setText(byteToHex(value));
        refreshByteCell(index);
        refreshOutput();
        selectByte(index);
        showStatus(QStringLiteral("已将字节 #%1 设置为 %2").arg(index).arg(byteToHex(value)));
    });

    connect(setBitButton, &QPushButton::clicked, this, [this]() {
        const int byteIndex = m_bitByteIndexSpin->value();
        quint8 bitMask = 0;
        QString bitDescription;
        if (!parseBitSelection(m_bitIndicesEdit->text(), &bitMask, &bitDescription)) {
            showStatus(QStringLiteral("位编号格式错误，请输入 0 到 7，例如 2,3,4 或 2-4"), true);
            m_bitIndicesEdit->setFocus();
            m_bitIndicesEdit->selectAll();
            return;
        }
        const bool value = m_bitValueCombo->currentData().toBool();
        if (!m_packet.setBits(byteIndex, bitMask, value)) {
            showStatus(QStringLiteral("字节偏移或位编号超出当前报文范围"), true);
            return;
        }
        refreshByteCell(byteIndex);
        refreshOutput();
        selectByte(byteIndex);
        showStatus(QStringLiteral("已将字节 #%1 的 bit %2 设置为 %3，当前字节为 %4")
                       .arg(byteIndex)
                       .arg(bitDescription)
                       .arg(value ? 1 : 0)
                       .arg(byteToHex(m_packet.byteAt(byteIndex))));
    });

    connect(m_bitIndicesEdit, &QLineEdit::returnPressed, setBitButton, &QPushButton::click);

    connect(setBitFieldButton, &QPushButton::clicked, this, [this]() {
        const int byteIndex = m_bitByteIndexSpin->value();
        quint8 bitMask = 0;
        QString bitDescription;
        if (!parseBitSelection(m_bitIndicesEdit->text(), &bitMask, &bitDescription)) {
            showStatus(QStringLiteral("位编号格式错误，请输入 0 到 7，例如 4,5,6 或 4-6"), true);
            m_bitIndicesEdit->setFocus();
            m_bitIndicesEdit->selectAll();
            return;
        }

        int fieldWidth = 0;
        for (int bit = 0; bit <= 7; ++bit) {
            if ((bitMask & static_cast<quint8>(1u << bit)) != 0) {
                ++fieldWidth;
            }
        }
        const int maximumValue = fieldWidth == 8 ? 255 : (1 << fieldWidth) - 1;
        const int fieldValue = m_bitFieldValueSpin->value();
        if (fieldValue > maximumValue) {
            showStatus(QStringLiteral("选中 %1 个位时，字段值只能是 0 到 %2")
                           .arg(fieldWidth)
                           .arg(maximumValue),
                       true);
            m_bitFieldValueSpin->setFocus();
            return;
        }

        if (!m_packet.setBitField(byteIndex,
                                  bitMask,
                                  static_cast<quint8>(fieldValue))) {
            showStatus(QStringLiteral("字节偏移或位字段数值超出范围"), true);
            return;
        }

        const QString binaryValue = QString::number(fieldValue, 2)
                                        .rightJustified(fieldWidth, QLatin1Char('0'));
        refreshByteCell(byteIndex);
        refreshOutput();
        selectByte(byteIndex);
        showStatus(QStringLiteral("已将字节 #%1 的 bit %2 写入字段值 %3（%4），当前字节为 %5")
                       .arg(byteIndex)
                       .arg(bitDescription)
                       .arg(fieldValue)
                       .arg(binaryValue)
                       .arg(byteToHex(m_packet.byteAt(byteIndex))));
    });

    connect(copyButton, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(m_packet.toHexString());
        showStatus(QStringLiteral("报文已复制到剪贴板"));
    });
}

void MainWindow::connectSignals()
{
    connect(m_lengthSpin,
            QOverload<int>::of(&QSpinBox::valueChanged),
            this,
            [this](int length) {
                m_packet.resize(length);
                updateIndexRanges();
                rebuildByteTable();
                refreshOutput();
                showStatus(QStringLiteral("报文长度已设置为 %1 字节").arg(length));
            });

    connect(m_bytesPerRowSpin,
            QOverload<int>::of(&QSpinBox::valueChanged),
            this,
            [this](int bytesPerRow) {
                const int currentByte = m_byteTable->currentRow() >= 0
                    ? m_byteTable->currentRow() * m_bytesPerRow + m_byteTable->currentColumn()
                    : -1;
                m_bytesPerRow = bytesPerRow;
                rebuildByteTable();
                if (currentByte >= 0 && currentByte < m_packet.length()) {
                    selectByte(currentByte);
                }
                showStatus(QStringLiteral("字节表已调整为每行 %1 字节").arg(bytesPerRow));
            });

    connect(m_byteTable, &QTableWidget::itemChanged, this, [this](QTableWidgetItem *item) {
        if (m_updatingTable || !item) {
            return;
        }

        const int byteIndex = item->row() * m_bytesPerRow + item->column();
        if (byteIndex >= m_packet.length()) {
            return;
        }

        quint8 value = 0;
        if (!parseHexByte(item->text(), &value)) {
            showStatus(QStringLiteral("表格单元格只接受 00 到 FF"), true);
            refreshByteCell(byteIndex);
            return;
        }

        m_packet.setByte(byteIndex, value);
        refreshByteCell(byteIndex);
        refreshOutput();
        showStatus(QStringLiteral("已将字节 #%1 设置为 %2").arg(byteIndex).arg(byteToHex(value)));
    });

    connect(m_byteTable, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int currentColumn, int, int) {
                const int byteIndex = currentRow * m_bytesPerRow + currentColumn;
                if (currentRow >= 0 && currentColumn >= 0 && byteIndex < m_packet.length()) {
                    m_byteIndexSpin->setValue(byteIndex);
                    m_bitByteIndexSpin->setValue(byteIndex);
                    m_byteValueEdit->setText(byteToHex(m_packet.byteAt(byteIndex)));
                }
            });

    connect(m_byteValueEdit, &QLineEdit::returnPressed, this, [this]() {
        const QList<QPushButton *> buttons = findChildren<QPushButton *>();
        for (QPushButton *button : buttons) {
            if (button->text() == QStringLiteral("设置字节")) {
                button->click();
                break;
            }
        }
    });
}

void MainWindow::updateIndexRanges()
{
    const int maximum = qMax(0, m_packet.length() - 1);
    m_byteIndexSpin->setRange(0, maximum);
    m_bitByteIndexSpin->setRange(0, maximum);
}

void MainWindow::rebuildByteTable()
{
    m_updatingTable = true;

    QStringList columnHeaders;
    columnHeaders.reserve(m_bytesPerRow);
    for (int column = 0; column < m_bytesPerRow; ++column) {
        columnHeaders.append(QStringLiteral("%1")
                                 .arg(column, 2, 16, QLatin1Char('0'))
                                 .toUpper());
    }
    m_byteTable->setColumnCount(m_bytesPerRow);
    m_byteTable->setHorizontalHeaderLabels(columnHeaders);
    m_byteTable->horizontalHeader()->setSectionResizeMode(
        m_bytesPerRow <= kDefaultBytesPerRow ? QHeaderView::Stretch
                                             : QHeaderView::ResizeToContents);

    const int rowCount = (m_packet.length() + m_bytesPerRow - 1) / m_bytesPerRow;
    m_byteTable->clearContents();
    m_byteTable->setRowCount(rowCount);

    QStringList rowHeaders;
    rowHeaders.reserve(rowCount);
    for (int row = 0; row < rowCount; ++row) {
        rowHeaders.append(QStringLiteral("%1")
                              .arg(row * m_bytesPerRow, 4, 16, QLatin1Char('0'))
                              .toUpper());
        for (int column = 0; column < m_bytesPerRow; ++column) {
            const int byteIndex = row * m_bytesPerRow + column;
            auto *item = new QTableWidgetItem();
            item->setTextAlignment(Qt::AlignCenter);
            if (byteIndex < m_packet.length()) {
                const quint8 value = m_packet.byteAt(byteIndex);
                item->setText(byteToHex(value));
                item->setToolTip(byteToolTip(byteIndex, value));
            } else {
                item->setFlags(Qt::NoItemFlags);
                item->setBackground(palette().brush(QPalette::Disabled, QPalette::Base));
            }
            m_byteTable->setItem(row, column, item);
        }
    }
    m_byteTable->setVerticalHeaderLabels(rowHeaders);

    m_updatingTable = false;
}

void MainWindow::refreshByteCell(int byteIndex)
{
    if (byteIndex < 0 || byteIndex >= m_packet.length()) {
        return;
    }

    QTableWidgetItem *item = m_byteTable->item(byteIndex / m_bytesPerRow,
                                               byteIndex % m_bytesPerRow);
    if (!item) {
        return;
    }

    m_updatingTable = true;
    const quint8 value = m_packet.byteAt(byteIndex);
    item->setText(byteToHex(value));
    item->setToolTip(byteToolTip(byteIndex, value));
    m_updatingTable = false;
}

void MainWindow::refreshOutput()
{
    m_outputEdit->setPlainText(m_packet.toHexString());
    m_outputInfoLabel->setText(QStringLiteral("共 %1 字节；格式：每字节两位十六进制，空格分隔")
                                   .arg(m_packet.length()));
}

void MainWindow::selectByte(int byteIndex)
{
    QTableWidgetItem *item = m_byteTable->item(byteIndex / m_bytesPerRow,
                                               byteIndex % m_bytesPerRow);
    if (!item) {
        return;
    }
    m_byteTable->setCurrentItem(item);
    m_byteTable->scrollToItem(item, QAbstractItemView::PositionAtCenter);
}

bool MainWindow::parseHexByte(const QString &text, quint8 *value) const
{
    QString normalized = text.trimmed();
    static const QRegularExpression validByte(
        QStringLiteral("^(?:0[xX])?[0-9A-Fa-f]{1,2}$"));
    if (!validByte.match(normalized).hasMatch()) {
        return false;
    }
    if (normalized.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
        normalized.remove(0, 2);
    }

    bool ok = false;
    const uint parsed = normalized.toUInt(&ok, 16);
    if (!ok || parsed > 0xFFu) {
        return false;
    }

    if (value) {
        *value = static_cast<quint8>(parsed);
    }
    return true;
}

bool MainWindow::parseBitSelection(const QString &text,
                                   quint8 *mask,
                                   QString *description) const
{
    QString normalized = text.trimmed();
    normalized.replace(QChar(0xFF0C), QLatin1Char(','));
    normalized.replace(QChar(0xFF1B), QLatin1Char(';'));
    normalized.replace(QChar(0xFF5E), QLatin1Char('~'));
    normalized.replace(QRegularExpression(QStringLiteral("\\s*([-~]|\u81f3)\\s*")),
                       QStringLiteral("\\1"));

    const QStringList tokens = normalized.split(
        QRegularExpression(QStringLiteral("[,;\\s]+")), QString::SkipEmptyParts);
    if (tokens.isEmpty()) {
        return false;
    }

    quint8 parsedMask = 0;
    static const QRegularExpression singleBit(QStringLiteral("^[0-7]$"));
    static const QRegularExpression bitRange(QStringLiteral("^([0-7])(?:[-~]|\u81f3)([0-7])$"));
    for (const QString &token : tokens) {
        if (singleBit.match(token).hasMatch()) {
            parsedMask = static_cast<quint8>(
                parsedMask | static_cast<quint8>(1u << token.toInt()));
            continue;
        }

        const QRegularExpressionMatch rangeMatch = bitRange.match(token);
        if (!rangeMatch.hasMatch()) {
            return false;
        }
        int first = rangeMatch.captured(1).toInt();
        int last = rangeMatch.captured(2).toInt();
        if (first > last) {
            qSwap(first, last);
        }
        for (int bit = first; bit <= last; ++bit) {
            parsedMask = static_cast<quint8>(
                parsedMask | static_cast<quint8>(1u << bit));
        }
    }

    if (parsedMask == 0) {
        return false;
    }
    if (mask) {
        *mask = parsedMask;
    }
    if (description) {
        QStringList bits;
        for (int bit = 0; bit <= 7; ++bit) {
            if ((parsedMask & static_cast<quint8>(1u << bit)) != 0) {
                bits.append(QString::number(bit));
            }
        }
        *description = bits.join(QLatin1Char(','));
    }
    return true;
}

void MainWindow::showStatus(const QString &message, bool isError)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(isError
                                     ? QStringLiteral("color: #b00020;")
                                     : QString());
}
