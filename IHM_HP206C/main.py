import sys
from collections import deque
from PyQt5.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout,
                             QHBoxLayout, QLabel, QComboBox, QPushButton, QGroupBox,
                             QTableWidget, QTableWidgetItem, QTabWidget, QSplitter, QStatusBar)
from PyQt5.QtCore import Qt, pyqtSignal, QObject
from PyQt5.QtGui import QFont, QColor
import pyqtgraph as pg
import serial.tools.list_ports

from serial_reader import SerialReader
from database import Database

# ── Signal bridge ──────────────────────────────────────────────────────────
class Bridge(QObject):
    new_data = pyqtSignal(dict)
bridge = Bridge()

# ── Couleurs ───────────────────────────────────────────────────────────────
NAVY   = "#1A3A6B"
GREEN  = "#4CAF50"
RED    = "#F44336"
ORANGE = "#FF9800"
BLUE   = "#2196F3"
BG     = "#1E2130"
CARD   = "#252A40"
TEXT   = "#E0E0E0"

# ── Seuils d'Alerte (Critère Enseignant) ──────────────────────────────────
SEUIL_TEMP_MAX = 30.0  # Exemple : Alerte si T > 30°C

# ── Carte valeur ───────────────────────────────────────────────────────────
class ValueCard(QWidget):
    def __init__(self, title, unit, color):
        super().__init__()
        layout = QVBoxLayout(self)
        layout.setSpacing(2)
        layout.setContentsMargins(10, 10, 10, 10)

        t = QLabel(title)
        t.setAlignment(Qt.AlignCenter)
        t.setStyleSheet(f"color:{color}; font-size:13px; font-weight:bold; background:transparent;")

        self.val = QLabel("--")
        self.val.setAlignment(Qt.AlignCenter)
        self.val.setStyleSheet(f"color:{TEXT}; font-size:34px; font-weight:bold; background:transparent;")

        u = QLabel(unit)
        u.setAlignment(Qt.AlignCenter)
        u.setStyleSheet(f"color:{color}; font-size:12px; background:transparent;")

        layout.addWidget(t)
        layout.addWidget(self.val)
        layout.addWidget(u)
        self.setFixedHeight(120)
        self.setStyleSheet(f"""
            QWidget {{
                background:{CARD};
                border-radius:12px;
                border: 2px solid {color};
            }}
        """)

    def update_val(self, v):
        self.val.setText(f"{v:.2f}")

# ── Fenetre principale ─────────────────────────────────────────────────────
class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("HP206C Baromètre — Projet EMB ENIB 2026  |  Wilfred & Marwa")
        self.setMinimumSize(1100, 750)
        self.setStyleSheet(f"background:{BG}; color:{TEXT};")

        self.db      = Database()
        self.reader  = None
        self.MAX     = 100
        self.x_data  = deque(maxlen=self.MAX)
        self.p_data  = deque(maxlen=self.MAX)
        self.t_data  = deque(maxlen=self.MAX)
        self.a_data  = deque(maxlen=self.MAX)
        self.counter = 0

        bridge.new_data.connect(self.on_data)
        self._build_ui()
        
        # SÉCURITÉ DÉMO : Charger l'historique existant automatiquement dès l'ouverture
        self._plo<t_history()

    # ── Construction UI ────────────────────────────────────────────────────
    def _build_ui(self):
        central = QWidget()
        self.setCentralWidget(central)
        root = QVBoxLayout(central)
        root.setSpacing(8)
        root.setContentsMargins(12, 8, 12, 8)

        # Header
        hdr = QHBoxLayout()
        lbl = QLabel("🌡  HP206C Baromètre — STM32 Nucleo F411RE  |  Wilfred & Marwa")
        lbl.setStyleSheet("color:white; font-size:15px; font-weight:bold;")
        hdr.addWidget(lbl)
        hdr.addStretch()

        hdr.addWidget(QLabel("Port COM :"))
        self.port_cb = QComboBox()
        self.port_cb.setStyleSheet(f"background:{CARD}; color:{TEXT}; padding:4px 8px; border-radius:6px; min-width:180px;")
        self._refresh_ports()
        hdr.addWidget(self.port_cb)

        btn_ref = QPushButton("↺")
        btn_ref.setFixedWidth(30)
        btn_ref.setStyleSheet(f"background:{CARD}; color:{TEXT}; border-radius:6px;")
        btn_ref.clicked.connect(self._refresh_ports)
        hdr.addWidget(btn_ref)

        self.btn_conn = QPushButton("  Connecter  ")
        self.btn_conn.setStyleSheet(f"background:{GREEN}; color:white; font-weight:bold; border-radius:6px; padding:5px 14px;")
        self.btn_conn.clicked.connect(self._toggle)
        hdr.addWidget(self.btn_conn)

        self.dot = QLabel("⬤")
        self.dot.setStyleSheet("color:gray; font-size:20px;")
        hdr.addWidget(self.dot)
        root.addLayout(hdr)

        # Cartes valeurs
        cards = QHBoxLayout()
        cards.setSpacing(10)
        self.card_p = ValueCard("PRESSION", "hPa", BLUE)
        self.card_t = ValueCard("TEMPERATURE", "°C", ORANGE)
        self.card_a = ValueCard("ALTITUDE", "m", GREEN)
        for c in [self.card_p, self.card_t, self.card_a]:
            cards.addWidget(c)
        root.addLayout(cards)

        # Onglets
        tabs = QTabWidget()
        tabs.setStyleSheet(f"""
            QTabWidget::pane {{ background:{CARD}; border-radius:10px; border:none; }}
            QTabBar::tab {{ background:{BG}; color:{TEXT}; padding:8px 20px; border-radius:6px; margin-right:4px; }}
            QTabBar::tab:selected {{ background:{NAVY}; color:white; font-weight:bold; }}
        """)

        # ── Tab 1 : Temps réel ──
        tab_rt = QWidget()
        rt_layout = QVBoxLayout(tab_rt)
        rt_layout.setSpacing(4)
        pg.setConfigOption('background', CARD)
        pg.setConfigOption('foreground', TEXT)

        self.plot_p = pg.PlotWidget(title="Pression (hPa)")
        self.plot_t = pg.PlotWidget(title="Température (°C)")
        self.plot_a = pg.PlotWidget(title="Altitude (m)")
        self.curve_p = self.plot_p.plot(pen=pg.mkPen(BLUE,   width=2), name="Pression")
        self.curve_t = self.plot_t.plot(pen=pg.mkPen(ORANGE, width=2), name="Température")
        self.curve_a = self.plot_a.plot(pen=pg.mkPen(GREEN,  width=2), name="Altitude")
        for pl in [self.plot_p, self.plot_t, self.plot_a]:
            pl.showGrid(x=True, y=True, alpha=0.3)
            pl.setLabel('bottom', 'Échantillons')
        self.plot_p.setLabel('left', 'hPa')
        self.plot_t.setLabel('left', '°C')
        self.plot_a.setLabel('left', 'm')

        rt_layout.addWidget(self.plot_p)
        rt_layout.addWidget(self.plot_t)
        rt_layout.addWidget(self.plot_a)
        tabs.addTab(tab_rt, "📈  Temps réel")

        # ── Tab 2 : Historique ──
        tab_hist = QWidget()
        hist_layout = QVBoxLayout(tab_hist)

        # Boutons d'action
        btn_row = QHBoxLayout()
        btn_load = QPushButton("🔄  Rafraîchir l'historique")
        btn_load.setStyleSheet(f"background:{NAVY}; color:white; padding:7px 16px; border-radius:7px; font-weight:bold;")
        btn_load.clicked.connect(self._plot_history) # Appelle la fonction globale qui met à jour les 2 éléments
        btn_row.addWidget(btn_load)
        btn_row.addStretch()
        hist_layout.addLayout(btn_row)

        # Splitter tableau + graphique historique
        splitter = QSplitter(Qt.Vertical)

        # Tableau
        self.table = QTableWidget(0, 4)
        self.table.setHorizontalHeaderLabels(["Horodatage", "Pression (hPa)", "Temp (°C)", "Altitude (m)"])
        self.table.setStyleSheet(f"""
            QTableWidget {{ background:{CARD}; color:{TEXT}; gridline-color:#333; border:none; }}
            QHeaderView::section {{ background:{NAVY}; color:white; font-weight:bold; padding:4px; }}
        """)
        self.table.horizontalHeader().setStretchLastSection(True)
        self.table.setEditTriggers(QTableWidget.NoEditTriggers)
        self.table.setSelectionBehavior(QTableWidget.SelectRows)
        splitter.addWidget(self.table)

        # Graphiques historique
        hist_graph_widget = QWidget()
        hgw_layout = QVBoxLayout(hist_graph_widget)
        hgw_layout.setContentsMargins(0, 0, 0, 0)
        lbl_hist = QLabel("📊 Graphiques de l'historique complet (Base de données SQLite)")
        lbl_hist.setStyleSheet(f"color:white; font-weight:bold; font-size:12px; padding:4px;")
        hgw_layout.addWidget(lbl_hist)

        self.hist_plot_p = pg.PlotWidget(title="Historique Pression (hPa)")
        self.hist_plot_t = pg.PlotWidget(title="Historique Température (°C)")
        self.hist_plot_a = pg.PlotWidget(title="Historique Altitude (m)")
        self.hist_curve_p = self.hist_plot_p.plot(pen=pg.mkPen(BLUE,   width=2))
        self.hist_curve_t = self.hist_plot_t.plot(pen=pg.mkPen(ORANGE, width=2))
        self.hist_curve_a = self.hist_plot_a.plot(pen=pg.mkPen(GREEN,  width=2))
        
        # Ajout d'une ligne de seuil critique sur le graphique de température
        self.seuil_line = pg.InfiniteLine(pos=SEUIL_TEMP_MAX, angle=0, pen=pg.mkPen(RED, width=1.5, style=Qt.DashLine))
        self.hist_plot_t.addItem(self.seuil_line)

        for pl in [self.hist_plot_p, self.hist_plot_t, self.hist_plot_a]:
            pl.showGrid(x=True, y=True, alpha=0.3)
            pl.setLabel('bottom', 'Index mesure')

        hgw_layout.addWidget(self.hist_plot_p)
        hgw_layout.addWidget(self.hist_plot_t)
        hgw_layout.addWidget(self.hist_plot_a)
        splitter.addWidget(hist_graph_widget)
        splitter.setSizes([300, 400])

        hist_layout.addWidget(splitter)
        tabs.addTab(tab_hist, "🗄️  Historique BDD")

        root.addWidget(tabs)

        # Status bar
        self.statusBar().setStyleSheet(f"background:{CARD}; color:{TEXT}; font-size:11px;")
        self.statusBar().showMessage("Prêt — Sélectionnez un port COM et cliquez Connecter")

    # ── Ports ──────────────────────────────────────────────────────────────
    def _refresh_ports(self):
        self.port_cb.clear()
        ports = serial.tools.list_ports.comports()
        for p in ports:
            self.port_cb.addItem(f"{p.device}  —  {p.description}", p.device)
        if not ports:
            self.port_cb.addItem("Aucun port détecté")

    # ── Connexion ──────────────────────────────────────────────────────────
    def _toggle(self):
        if self.reader and self.reader.running:
            self.reader.stop()
            self.reader = None
            self.btn_conn.setText("  Connecter  ")
            self.btn_conn.setStyleSheet(f"background:{GREEN}; color:white; font-weight:bold; border-radius:6px; padding:5px 14px;")
            self.dot.setStyleSheet("color:gray; font-size:20px;")
            self.statusBar().showMessage("Déconnecté")
        else:
            port = self.port_cb.currentData()
            if not port:
                self.statusBar().showMessage("Aucun port sélectionné !")
                return
            self.reader = SerialReader(port, 115200, lambda d: bridge.new_data.emit(d))
            self.reader.start()
            self.btn_conn.setText("  Déconnecter  ")
            self.btn_conn.setStyleSheet(f"background:{RED}; color:white; font-weight:bold; border-radius:6px; padding:5px 14px;")
            self.dot.setStyleSheet(f"color:{GREEN}; font-size:20px;")
            self.statusBar().showMessage(f"Connecté sur {port} — 115200 baud — En attente de données...")

    # ── Nouvelle donnée ────────────────────────────────────────────────────
    def on_data(self, data):
        if "error" in data:
            self.statusBar().showMessage(f"Erreur série : {data['error']}")
            self.dot.setStyleSheet(f"color:{RED}; font-size:20px;")
            return

        p = data["pression"]
        t = data["temperature"]
        a = data["altitude"]

        # Cartes
        self.card_p.update_val(p)
        self.card_t.update_val(t)
        self.card_a.update_val(a)

        # Graphiques temps réel
        self.counter += 1
        self.x_data.append(self.counter)
        self.p_data.append(p)
        self.t_data.append(t)
        self.a_data.append(a)
        self.curve_p.setData(list(self.x_data), list(self.p_data))
        self.curve_t.setData(list(self.x_data), list(self.t_data))
        self.curve_a.setData(list(self.x_data), list(self.a_data))

        # BDD
        self.db.insert(p, t, a)
        self.statusBar().showMessage(
            f"P:{p:.2f} hPa  |  T:{t:.2f}°C  |  A:{a:.2f}m  |  {self.counter} mesures enregistrées en BDD")

    # ── Historique tableau (Texte Visible & Alertes) ───────────────────────
    def _load_history(self):
        rows = self.db.get_history(500)
        self.table.setRowCount(0)
        for row in rows:
            ri = self.table.rowCount()
            self.table.insertRow(ri)
            
            # Extraction des données de la ligne pour vérification du seuil
            _, _, temp, _ = row 
            
            for ci, val in enumerate(row):
                item = QTableWidgetItem(str(val))
                item.setTextAlignment(Qt.AlignCenter)
                
                # CORRECTION CRITIQUE : Forcer le texte en blanc clair
                item.setForeground(QColor("#FFFFFF"))
                
                # CRITÈRE ENSEIGNANT : Alerte visuelle si la température dépasse le seuil
                if temp > SEUIL_TEMP_MAX:
                    item.setBackground(QColor("#5C1D1D"))  # Fond rouge sombre très pro
                    item.setToolTip("Seuil critique dépassé !")
                
                self.table.setItem(ri, ci, item)

    # ── Historique graphique ───────────────────────────────────────────────
    def _plot_history(self):
        rows = self.db.get_history(500)
        if not rows:
            self.statusBar().showMessage("Aucune donnée en base — connectez d'abord le capteur")
            return
            
        # Inverser pour l'ordre chronologique exact
        rows = list(reversed(rows))
        x  = list(range(len(rows)))
        ps = [r[1] for r in rows]
        ts = [r[2] for r in rows]
        as_ = [r[3] for r in rows]

        self.hist_curve_p.setData(x, ps)
        self.hist_curve_t.setData(x, ts)
        self.hist_curve_a.setData(x, as_)

        # Mettre à jour le tableau en arrière-plan en même temps
        self._load_history()
        self.statusBar().showMessage(
            f"IHM synchronisée — {len(rows)} points chargés depuis la BDD SQLite")

    def closeEvent(self, event):
        if self.reader:
            self.reader.stop()
        self.db.close()
        event.accept()

# ── Lancement ──────────────────────────────────────────────────────────────
if __name__ == "__main__":
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    win = MainWindow()
    win.show()
    sys.exit(app.exec_())