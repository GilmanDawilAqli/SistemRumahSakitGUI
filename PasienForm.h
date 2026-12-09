#pragma once
#include <msclr/marshal_cppstd.h>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <ctime>
#include "Database.h"

namespace SistemRumahSakitGUI {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	public ref class PasienForm : public System::Windows::Forms::Form
	{
	private:
		String^ namaPetugasAktif;
		String^ rolePetugasAktif;

	public:
		PasienForm(String^ namaPetugas, String^ rolePetugas)
		{
			InitializeComponent();
			namaPetugasAktif = namaPetugas;
			rolePetugasAktif = rolePetugas;
			lblPetugas->Text = "Petugas: " + namaPetugasAktif + "  |  " + rolePetugasAktif;
		}

	private:
		void generateNoRMGUI() {
			MYSQL* conn = connectDatabase();
			int nextId = 1;
			if (conn) {
				if (mysql_query(conn, "SELECT COALESCE(MAX(id), 0) + 1 FROM pasien") == 0) {
					MYSQL_RES* res = mysql_store_result(conn);
					if (res) {
						MYSQL_ROW row = mysql_fetch_row(res);
						if (row && row[0]) nextId = std::stoi(row[0]);
						mysql_free_result(res);
					}
				}
				mysql_close(conn);
			}
			std::ostringstream oss;
			oss << "RM-2026-" << std::setw(4) << std::setfill('0') << nextId;
			lblNoRM->Text = gcnew String(oss.str().c_str());
		}

		void loadDataPasien(String^ keyword) {
			dgvPasien->Columns->Clear();
			dgvPasien->Rows->Clear();

			array<String^>^ headers = {
				"No. RM", "NIK", "Nama Pasien", "L/P", "Umur", "Alamat",
				"Layanan", "No. BPJS", "Kelas", "Faskes 1", "No. Rujukan",
				"Poli Tujuan", "Keluhan", "Petugas"
			};
			for each(String ^ h in headers) {
				dgvPasien->Columns->Add(h, h);
			}

			MYSQL* conn = connectDatabase();
			if (!conn) return;

			std::string query = "SELECT no_rm, nik, nama_pasien, jenis_kelamin, umur, alamat, "
				"jenis_layanan, no_bpjs, kelas_bpjs, faskes_asal, no_rujukan, "
				"poli_tujuan, keluhan, petugas_pencatat FROM pasien ";

			if (!System::String::IsNullOrWhiteSpace(keyword)) {
				std::string key = escapeString(conn, msclr::interop::marshal_as<std::string>(keyword));
				query += "WHERE no_rm LIKE '%" + key + "%' OR nik LIKE '%" + key + "%' OR nama_pasien LIKE '%" + key + "%' ";
			}
			query += "ORDER BY id DESC";

			if (mysql_query(conn, query.c_str()) == 0) {
				MYSQL_RES* res = mysql_store_result(conn);
				if (res) {
					MYSQL_ROW row;
					while ((row = mysql_fetch_row(res))) {
						array<String^>^ baris = gcnew array<String^>(14);
						for (int i = 0; i < 14; i++) {
							baris[i] = row[i] ? gcnew String(row[i]) : "-";
						}
						dgvPasien->Rows->Add(baris);
					}
					mysql_free_result(res);
				}
			}
			mysql_close(conn);
		}

		void resetInputForm() {
			generateNoRMGUI();
			txtNIK->Clear();
			txtNama->Clear();
			cmbJK->SelectedIndex = 0;
			numUmur->Value = 20;
			txtAlamat->Clear();
			cmbPoli->SelectedIndex = 0;
			txtKeluhan->Clear();
			rbUmum->Checked = true;
			txtNoBPJS->Clear();
			cmbKelasBPJS->SelectedIndex = 2;
			txtFaskes->Clear();
			txtRujukan->Clear();
		}

	private: System::Void PasienForm_Load(System::Object^ sender, System::EventArgs^ e) {
		resetInputForm();
		loadDataPasien("");
	}

	private: System::Void rbBPJS_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		grpBPJS->Enabled = rbBPJS->Checked;
	}

	private: System::Void dgvPasien_CellClick(System::Object^ sender, System::Windows::Forms::DataGridViewCellEventArgs^ e) {
		if (e->RowIndex < 0) return;
		DataGridViewRow^ r = dgvPasien->Rows[e->RowIndex];
		lblNoRM->Text = r->Cells[0]->Value->ToString();
		txtNIK->Text = r->Cells[1]->Value->ToString();
		txtNama->Text = r->Cells[2]->Value->ToString();
		cmbJK->Text = r->Cells[3]->Value->ToString();
		numUmur->Value = System::Convert::ToDecimal(r->Cells[4]->Value);
		txtAlamat->Text = r->Cells[5]->Value->ToString();

		String^ layanan = r->Cells[6]->Value->ToString();
		if (layanan == "BPJS") {
			rbBPJS->Checked = true;
			txtNoBPJS->Text = r->Cells[7]->Value->ToString();
			cmbKelasBPJS->Text = r->Cells[8]->Value->ToString();
			txtFaskes->Text = r->Cells[9]->Value->ToString();
			txtRujukan->Text = r->Cells[10]->Value->ToString();
		}
		else {
			rbUmum->Checked = true;
			txtNoBPJS->Clear();
			txtFaskes->Clear();
			txtRujukan->Clear();
		}
		cmbPoli->Text = r->Cells[11]->Value->ToString();
		txtKeluhan->Text = r->Cells[12]->Value->ToString();
	}

	private: System::Void btnTambah_Click(System::Object^ sender, System::EventArgs^ e) {
		if (txtNIK->Text->Length != 16) {
			MessageBox::Show("NIK wajib berjumlah 16 digit!", "Validasi", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}
		if (System::String::IsNullOrWhiteSpace(txtNama->Text) || System::String::IsNullOrWhiteSpace(txtKeluhan->Text)) {
			MessageBox::Show("Nama pasien dan keluhan wajib diisi!", "Validasi", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}
		if (rbBPJS->Checked && txtNoBPJS->Text->Length != 13) {
			MessageBox::Show("Nomor Kartu BPJS wajib berjumlah 13 digit!", "Validasi", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}

		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string noRM = escapeString(conn, msclr::interop::marshal_as<std::string>(lblNoRM->Text));
		std::string nik = escapeString(conn, msclr::interop::marshal_as<std::string>(txtNIK->Text));
		std::string nama = escapeString(conn, msclr::interop::marshal_as<std::string>(txtNama->Text));
		std::string jk = escapeString(conn, msclr::interop::marshal_as<std::string>(cmbJK->Text));
		std::string umur = std::to_string((int)numUmur->Value);
		std::string alamat = escapeString(conn, msclr::interop::marshal_as<std::string>(txtAlamat->Text));
		std::string poli = escapeString(conn, msclr::interop::marshal_as<std::string>(cmbPoli->Text));
		std::string keluhan = escapeString(conn, msclr::interop::marshal_as<std::string>(txtKeluhan->Text));
		String^ petugasLocal = namaPetugasAktif;
		std::string petugas = escapeString(conn, msclr::interop::marshal_as<std::string>(petugasLocal));

		std::string layanan = rbBPJS->Checked ? "BPJS" : "Umum";
		std::string noBpjs = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtNoBPJS->Text)) : "-";
		std::string kelas = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(cmbKelasBPJS->Text)) : "-";
		std::string faskes = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtFaskes->Text)) : "-";
		std::string rujukan = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtRujukan->Text)) : "-";

		std::string query = "INSERT INTO pasien (no_rm, nik, nama_pasien, jenis_kelamin, umur, alamat, "
			"jenis_layanan, no_bpjs, kelas_bpjs, faskes_asal, no_rujukan, poli_tujuan, keluhan, petugas_pencatat) VALUES ('" +
			noRM + "', '" + nik + "', '" + nama + "', '" + jk + "', " + umur + ", '" + alamat + "', '" +
			layanan + "', '" + noBpjs + "', '" + kelas + "', '" + faskes + "', '" + rujukan + "', '" +
			poli + "', '" + keluhan + "', '" + petugas + "')";

		if (mysql_query(conn, query.c_str()) == 0) {
			MessageBox::Show("Pasien berhasil didaftarkan dengan No. RM: " + lblNoRM->Text, "Sukses", MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetInputForm();
			loadDataPasien("");
		}
		else {
			MessageBox::Show("Gagal menyimpan: " + gcnew String(mysql_error(conn)), "Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
		mysql_close(conn);
	}

	private: System::Void btnUpdate_Click(System::Object^ sender, System::EventArgs^ e) {
		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string noRM = escapeString(conn, msclr::interop::marshal_as<std::string>(lblNoRM->Text));
		std::string nama = escapeString(conn, msclr::interop::marshal_as<std::string>(txtNama->Text));
		std::string alamat = escapeString(conn, msclr::interop::marshal_as<std::string>(txtAlamat->Text));
		std::string poli = escapeString(conn, msclr::interop::marshal_as<std::string>(cmbPoli->Text));
		std::string keluhan = escapeString(conn, msclr::interop::marshal_as<std::string>(txtKeluhan->Text));
		std::string layanan = rbBPJS->Checked ? "BPJS" : "Umum";
		std::string noBpjs = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtNoBPJS->Text)) : "-";
		std::string kelas = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(cmbKelasBPJS->Text)) : "-";
		std::string faskes = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtFaskes->Text)) : "-";
		std::string rujukan = rbBPJS->Checked ? escapeString(conn, msclr::interop::marshal_as<std::string>(txtRujukan->Text)) : "-";

		std::string query = "UPDATE pasien SET nama_pasien='" + nama + "', alamat='" + alamat +
			"', jenis_layanan='" + layanan + "', no_bpjs='" + noBpjs + "', kelas_bpjs='" + kelas +
			"', faskes_asal='" + faskes + "', no_rujukan='" + rujukan + "', poli_tujuan='" + poli +
			"', keluhan='" + keluhan + "' WHERE no_rm='" + noRM + "'";

		if (mysql_query(conn, query.c_str()) == 0) {
			MessageBox::Show("Data pasien " + lblNoRM->Text + " berhasil diperbarui!", "Sukses", MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetInputForm();
			loadDataPasien("");
		}
		else {
			MessageBox::Show("Gagal update: " + gcnew String(mysql_error(conn)), "Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
		mysql_close(conn);
	}

	private: System::Void btnHapus_Click(System::Object^ sender, System::EventArgs^ e) {
		if (MessageBox::Show("Yakin hapus permanen data pasien " + lblNoRM->Text + "?", "Konfirmasi Hapus",
			MessageBoxButtons::YesNo, MessageBoxIcon::Question) != System::Windows::Forms::DialogResult::Yes) {
			return;
		}

		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string noRM = escapeString(conn, msclr::interop::marshal_as<std::string>(lblNoRM->Text));
		std::string delQuery = "DELETE FROM pasien WHERE no_rm = '" + noRM + "'";

		if (mysql_query(conn, delQuery.c_str()) == 0) {
			mysql_query(conn, "ALTER TABLE pasien AUTO_INCREMENT = 1");
			MessageBox::Show("Data pasien berhasil dihapus.", "Sukses", MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetInputForm();
			loadDataPasien("");
		}
		mysql_close(conn);
	}

	private: System::Void btnReset_Click(System::Object^ sender, System::EventArgs^ e) {
		resetInputForm();
	}

	private: System::Void btnCari_Click(System::Object^ sender, System::EventArgs^ e) {
		loadDataPasien(txtCari->Text);
	}

	private: System::Void btnRefresh_Click(System::Object^ sender, System::EventArgs^ e) {
		txtCari->Clear();
		loadDataPasien("");
	}

	private: System::Void btnExport_Click(System::Object^ sender, System::EventArgs^ e) {
		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string query = "SELECT no_rm, nik, nama_pasien, jenis_kelamin, umur, alamat, "
			"jenis_layanan, no_bpjs, kelas_bpjs, faskes_asal, no_rujukan, "
			"poli_tujuan, keluhan, petugas_pencatat, tanggal_daftar FROM pasien ORDER BY id ASC";

		if (mysql_query(conn, query.c_str()) == 0) {
			MYSQL_RES* res = mysql_store_result(conn);
			if (res && mysql_num_rows(res) > 0) {
				time_t now = time(nullptr);
				tm ltm{};
				localtime_s(&ltm, &now);
				std::ostringstream fname;
				fname << "Laporan_Pasien_SIMRS_" << (1900 + ltm.tm_year)
					<< std::setw(2) << std::setfill('0') << (1 + ltm.tm_mon)
					<< std::setw(2) << std::setfill('0') << ltm.tm_mday << "_"
					<< std::setw(2) << std::setfill('0') << ltm.tm_hour
					<< std::setw(2) << std::setfill('0') << ltm.tm_min
					<< std::setw(2) << std::setfill('0') << ltm.tm_sec << ".csv";

				std::ofstream file(fname.str(), std::ios::binary);
				file << "\xEF\xBB\xBF" << "sep=;\n";
				file << "No. RM;NIK;Nama Pasien;L/P;Umur;Alamat;Layanan;No. BPJS;Kelas;Faskes 1;No. Rujukan;Poli;Keluhan;Petugas;Tanggal Daftar\n";

				MYSQL_ROW row;
				while ((row = mysql_fetch_row(res))) {
					for (int i = 0; i < 15; i++) {
						std::string val = row[i] ? row[i] : "-";
						for (char& c : val) if (c == ';' || c == '\n' || c == '\r') c = ' ';
						if ((i == 1 || i == 7) && val != "-") file << "=\"" << val << "\"";
						else file << val;
						file << (i < 14 ? ";" : "\n");
					}
				}
				file.close();
				MessageBox::Show("Export berhasil!\nFile: " + gcnew String(fname.str().c_str()), "Export Excel", MessageBoxButtons::OK, MessageBoxIcon::Information);
			}
			if (res) mysql_free_result(res);
		}
		mysql_close(conn);
	}

	private: System::Void btnLogout_Click(System::Object^ sender, System::EventArgs^ e) {
		this->Close();
	}

	protected:
		~PasienForm()
		{
			if (components)
			{
				delete components;
			}
		}

	private: System::Windows::Forms::Panel^ pnlTopBar;
	private: System::Windows::Forms::Label^ lblHeaderTitle;
	private: System::Windows::Forms::Label^ lblPetugas;
	private: System::Windows::Forms::Button^ btnLogout;
	private: System::Windows::Forms::GroupBox^ groupBox1;
	private: System::Windows::Forms::Panel^ pnlNoRMBadge;
	private: System::Windows::Forms::Label^ lblNoRMTitle;
	private: System::Windows::Forms::Label^ lblNoRM;
	private: System::Windows::Forms::Label^ label1;
	private: System::Windows::Forms::TextBox^ txtNIK;
	private: System::Windows::Forms::Label^ label2;
	private: System::Windows::Forms::TextBox^ txtNama;
	private: System::Windows::Forms::Label^ label3;
	private: System::Windows::Forms::ComboBox^ cmbJK;
	private: System::Windows::Forms::Label^ label4;
	private: System::Windows::Forms::NumericUpDown^ numUmur;
	private: System::Windows::Forms::Label^ label6;
	private: System::Windows::Forms::ComboBox^ cmbPoli;
	private: System::Windows::Forms::Label^ label5;
	private: System::Windows::Forms::TextBox^ txtAlamat;
	private: System::Windows::Forms::Label^ label7;
	private: System::Windows::Forms::TextBox^ txtKeluhan;
	private: System::Windows::Forms::RadioButton^ rbUmum;
	private: System::Windows::Forms::RadioButton^ rbBPJS;
	private: System::Windows::Forms::GroupBox^ grpBPJS;
	private: System::Windows::Forms::Label^ label8;
	private: System::Windows::Forms::TextBox^ txtNoBPJS;
	private: System::Windows::Forms::Label^ label11;
	private: System::Windows::Forms::ComboBox^ cmbKelasBPJS;
	private: System::Windows::Forms::Label^ label9;
	private: System::Windows::Forms::TextBox^ txtFaskes;
	private: System::Windows::Forms::Label^ label10;
	private: System::Windows::Forms::TextBox^ txtRujukan;
	private: System::Windows::Forms::Button^ btnTambah;
	private: System::Windows::Forms::Button^ btnUpdate;
	private: System::Windows::Forms::Button^ btnReset;
	private: System::Windows::Forms::Button^ btnHapus;
	private: System::Windows::Forms::GroupBox^ groupBox2;
	private: System::Windows::Forms::TextBox^ txtCari;
	private: System::Windows::Forms::Button^ btnCari;
	private: System::Windows::Forms::Button^ btnRefresh;
	private: System::Windows::Forms::DataGridView^ dgvPasien;
	private: System::Windows::Forms::Label^ lblHintTable;
	private: System::Windows::Forms::Button^ btnExport;

	private:
		System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle1 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle2 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle3 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(PasienForm::typeid));
			this->pnlTopBar = (gcnew System::Windows::Forms::Panel());
			this->btnLogout = (gcnew System::Windows::Forms::Button());
			this->lblPetugas = (gcnew System::Windows::Forms::Label());
			this->lblHeaderTitle = (gcnew System::Windows::Forms::Label());
			this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
			this->btnHapus = (gcnew System::Windows::Forms::Button());
			this->btnReset = (gcnew System::Windows::Forms::Button());
			this->btnUpdate = (gcnew System::Windows::Forms::Button());
			this->btnTambah = (gcnew System::Windows::Forms::Button());
			this->grpBPJS = (gcnew System::Windows::Forms::GroupBox());
			this->txtRujukan = (gcnew System::Windows::Forms::TextBox());
			this->label10 = (gcnew System::Windows::Forms::Label());
			this->txtFaskes = (gcnew System::Windows::Forms::TextBox());
			this->label9 = (gcnew System::Windows::Forms::Label());
			this->cmbKelasBPJS = (gcnew System::Windows::Forms::ComboBox());
			this->label11 = (gcnew System::Windows::Forms::Label());
			this->txtNoBPJS = (gcnew System::Windows::Forms::TextBox());
			this->label8 = (gcnew System::Windows::Forms::Label());
			this->rbBPJS = (gcnew System::Windows::Forms::RadioButton());
			this->rbUmum = (gcnew System::Windows::Forms::RadioButton());
			this->txtKeluhan = (gcnew System::Windows::Forms::TextBox());
			this->label7 = (gcnew System::Windows::Forms::Label());
			this->txtAlamat = (gcnew System::Windows::Forms::TextBox());
			this->label5 = (gcnew System::Windows::Forms::Label());
			this->cmbPoli = (gcnew System::Windows::Forms::ComboBox());
			this->label6 = (gcnew System::Windows::Forms::Label());
			this->numUmur = (gcnew System::Windows::Forms::NumericUpDown());
			this->label4 = (gcnew System::Windows::Forms::Label());
			this->cmbJK = (gcnew System::Windows::Forms::ComboBox());
			this->label3 = (gcnew System::Windows::Forms::Label());
			this->txtNama = (gcnew System::Windows::Forms::TextBox());
			this->label2 = (gcnew System::Windows::Forms::Label());
			this->txtNIK = (gcnew System::Windows::Forms::TextBox());
			this->label1 = (gcnew System::Windows::Forms::Label());
			this->pnlNoRMBadge = (gcnew System::Windows::Forms::Panel());
			this->lblNoRM = (gcnew System::Windows::Forms::Label());
			this->lblNoRMTitle = (gcnew System::Windows::Forms::Label());
			this->groupBox2 = (gcnew System::Windows::Forms::GroupBox());
			this->btnExport = (gcnew System::Windows::Forms::Button());
			this->lblHintTable = (gcnew System::Windows::Forms::Label());
			this->dgvPasien = (gcnew System::Windows::Forms::DataGridView());
			this->btnRefresh = (gcnew System::Windows::Forms::Button());
			this->btnCari = (gcnew System::Windows::Forms::Button());
			this->txtCari = (gcnew System::Windows::Forms::TextBox());
			this->pnlTopBar->SuspendLayout();
			this->groupBox1->SuspendLayout();
			this->grpBPJS->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numUmur))->BeginInit();
			this->pnlNoRMBadge->SuspendLayout();
			this->groupBox2->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPasien))->BeginInit();
			this->SuspendLayout();
			// 
			// pnlTopBar
			// 
			this->pnlTopBar->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->pnlTopBar->Controls->Add(this->btnLogout);
			this->pnlTopBar->Controls->Add(this->lblPetugas);
			this->pnlTopBar->Controls->Add(this->lblHeaderTitle);
			this->pnlTopBar->Dock = System::Windows::Forms::DockStyle::Top;
			this->pnlTopBar->Location = System::Drawing::Point(0, 0);
			this->pnlTopBar->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlTopBar->Name = L"pnlTopBar";
			this->pnlTopBar->Size = System::Drawing::Size(1653, 71);
			this->pnlTopBar->TabIndex = 0;
			// 
			// btnLogout
			// 
			this->btnLogout->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(220)), static_cast<System::Int32>(static_cast<System::Byte>(38)),
				static_cast<System::Int32>(static_cast<System::Byte>(38)));
			this->btnLogout->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnLogout->FlatAppearance->BorderSize = 0;
			this->btnLogout->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnLogout->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9, System::Drawing::FontStyle::Bold));
			this->btnLogout->ForeColor = System::Drawing::Color::White;
			this->btnLogout->Location = System::Drawing::Point(1485, 15);
			this->btnLogout->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnLogout->Name = L"btnLogout";
			this->btnLogout->Size = System::Drawing::Size(141, 42);
			this->btnLogout->TabIndex = 2;
			this->btnLogout->Text = L"Logout";
			this->btnLogout->UseVisualStyleBackColor = false;
			this->btnLogout->Click += gcnew System::EventHandler(this, &PasienForm::btnLogout_Click);
			// 
			// lblPetugas
			// 
			this->lblPetugas->AutoSize = true;
			this->lblPetugas->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->lblPetugas->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(203)), static_cast<System::Int32>(static_cast<System::Byte>(213)),
				static_cast<System::Int32>(static_cast<System::Byte>(225)));
			this->lblPetugas->Location = System::Drawing::Point(1000, 25);
			this->lblPetugas->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblPetugas->Name = L"lblPetugas";
			this->lblPetugas->Size = System::Drawing::Size(107, 21);
			this->lblPetugas->TabIndex = 1;
			this->lblPetugas->Text = L"Petugas Aktif";
			// 
			// lblHeaderTitle
			// 
			this->lblHeaderTitle->AutoSize = true;
			this->lblHeaderTitle->Font = (gcnew System::Drawing::Font(L"Segoe UI", 12.5F, System::Drawing::FontStyle::Bold));
			this->lblHeaderTitle->ForeColor = System::Drawing::Color::White;
			this->lblHeaderTitle->Location = System::Drawing::Point(27, 21);
			this->lblHeaderTitle->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblHeaderTitle->Name = L"lblHeaderTitle";
			this->lblHeaderTitle->Size = System::Drawing::Size(461, 25);
			this->lblHeaderTitle->TabIndex = 0;
			this->lblHeaderTitle->Text = L"SIMRS  |  Pelayanan & Rekam Medis Pasien";
			// 
			// groupBox1
			// 
			this->groupBox1->BackColor = System::Drawing::Color::White;
			this->groupBox1->Controls->Add(this->btnHapus);
			this->groupBox1->Controls->Add(this->btnReset);
			this->groupBox1->Controls->Add(this->btnUpdate);
			this->groupBox1->Controls->Add(this->btnTambah);
			this->groupBox1->Controls->Add(this->grpBPJS);
			this->groupBox1->Controls->Add(this->rbBPJS);
			this->groupBox1->Controls->Add(this->rbUmum);
			this->groupBox1->Controls->Add(this->txtKeluhan);
			this->groupBox1->Controls->Add(this->label7);
			this->groupBox1->Controls->Add(this->txtAlamat);
			this->groupBox1->Controls->Add(this->label5);
			this->groupBox1->Controls->Add(this->cmbPoli);
			this->groupBox1->Controls->Add(this->label6);
			this->groupBox1->Controls->Add(this->numUmur);
			this->groupBox1->Controls->Add(this->label4);
			this->groupBox1->Controls->Add(this->cmbJK);
			this->groupBox1->Controls->Add(this->label3);
			this->groupBox1->Controls->Add(this->txtNama);
			this->groupBox1->Controls->Add(this->label2);
			this->groupBox1->Controls->Add(this->txtNIK);
			this->groupBox1->Controls->Add(this->label1);
			this->groupBox1->Controls->Add(this->pnlNoRMBadge);
			this->groupBox1->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->groupBox1->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->groupBox1->Location = System::Drawing::Point(24, 89);
			this->groupBox1->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox1->Name = L"groupBox1";
			this->groupBox1->Padding = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox1->Size = System::Drawing::Size(620, 775);
			this->groupBox1->TabIndex = 1;
			this->groupBox1->TabStop = false;
			this->groupBox1->Text = L"  Formulir Registrasi & Biodata Pasien  ";
			// 
			// btnHapus
			// 
			this->btnHapus->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(220)), static_cast<System::Int32>(static_cast<System::Byte>(38)),
				static_cast<System::Int32>(static_cast<System::Byte>(38)));
			this->btnHapus->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnHapus->FlatAppearance->BorderSize = 0;
			this->btnHapus->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnHapus->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnHapus->ForeColor = System::Drawing::Color::White;
			this->btnHapus->Location = System::Drawing::Point(317, 711);
			this->btnHapus->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnHapus->Name = L"btnHapus";
			this->btnHapus->Size = System::Drawing::Size(281, 44);
			this->btnHapus->TabIndex = 14;
			this->btnHapus->Text = L"Hapus Data";
			this->btnHapus->UseVisualStyleBackColor = false;
			this->btnHapus->Click += gcnew System::EventHandler(this, &PasienForm::btnHapus_Click);
			// 
			// btnReset
			// 
			this->btnReset->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(226)), static_cast<System::Int32>(static_cast<System::Byte>(232)),
				static_cast<System::Int32>(static_cast<System::Byte>(240)));
			this->btnReset->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnReset->FlatAppearance->BorderSize = 0;
			this->btnReset->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnReset->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnReset->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(51)), static_cast<System::Int32>(static_cast<System::Byte>(65)),
				static_cast<System::Int32>(static_cast<System::Byte>(85)));
			this->btnReset->Location = System::Drawing::Point(21, 711);
			this->btnReset->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnReset->Name = L"btnReset";
			this->btnReset->Size = System::Drawing::Size(281, 44);
			this->btnReset->TabIndex = 13;
			this->btnReset->Text = L"Reset Form";
			this->btnReset->UseVisualStyleBackColor = false;
			this->btnReset->Click += gcnew System::EventHandler(this, &PasienForm::btnReset_Click);
			// 
			// btnUpdate
			// 
			this->btnUpdate->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(37)), static_cast<System::Int32>(static_cast<System::Byte>(99)),
				static_cast<System::Int32>(static_cast<System::Byte>(235)));
			this->btnUpdate->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnUpdate->FlatAppearance->BorderSize = 0;
			this->btnUpdate->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnUpdate->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnUpdate->ForeColor = System::Drawing::Color::White;
			this->btnUpdate->Location = System::Drawing::Point(317, 655);
			this->btnUpdate->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnUpdate->Name = L"btnUpdate";
			this->btnUpdate->Size = System::Drawing::Size(281, 47);
			this->btnUpdate->TabIndex = 12;
			this->btnUpdate->Text = L"Update Data";
			this->btnUpdate->UseVisualStyleBackColor = false;
			this->btnUpdate->Click += gcnew System::EventHandler(this, &PasienForm::btnUpdate_Click);
			// 
			// btnTambah
			// 
			this->btnTambah->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(13)), static_cast<System::Int32>(static_cast<System::Byte>(148)),
				static_cast<System::Int32>(static_cast<System::Byte>(136)));
			this->btnTambah->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnTambah->FlatAppearance->BorderSize = 0;
			this->btnTambah->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnTambah->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnTambah->ForeColor = System::Drawing::Color::White;
			this->btnTambah->Location = System::Drawing::Point(21, 655);
			this->btnTambah->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnTambah->Name = L"btnTambah";
			this->btnTambah->Size = System::Drawing::Size(281, 47);
			this->btnTambah->TabIndex = 11;
			this->btnTambah->Text = L"Simpan Pasien";
			this->btnTambah->UseVisualStyleBackColor = false;
			this->btnTambah->Click += gcnew System::EventHandler(this, &PasienForm::btnTambah_Click);
			// 
			// grpBPJS
			// 
			this->grpBPJS->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->grpBPJS->Controls->Add(this->txtRujukan);
			this->grpBPJS->Controls->Add(this->label10);
			this->grpBPJS->Controls->Add(this->txtFaskes);
			this->grpBPJS->Controls->Add(this->label9);
			this->grpBPJS->Controls->Add(this->cmbKelasBPJS);
			this->grpBPJS->Controls->Add(this->label11);
			this->grpBPJS->Controls->Add(this->txtNoBPJS);
			this->grpBPJS->Controls->Add(this->label8);
			this->grpBPJS->Enabled = false;
			this->grpBPJS->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->grpBPJS->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(118)),
				static_cast<System::Int32>(static_cast<System::Byte>(110)));
			this->grpBPJS->Location = System::Drawing::Point(21, 391);
			this->grpBPJS->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->grpBPJS->Name = L"grpBPJS";
			this->grpBPJS->Padding = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->grpBPJS->Size = System::Drawing::Size(577, 246);
			this->grpBPJS->TabIndex = 10;
			this->grpBPJS->TabStop = false;
			this->grpBPJS->Text = L"  Kelengkapan Administrasi BPJS Kesehatan  ";
			// 
			// txtRujukan
			// 
			this->txtRujukan->BackColor = System::Drawing::Color::White;
			this->txtRujukan->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtRujukan->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtRujukan->Location = System::Drawing::Point(19, 187);
			this->txtRujukan->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtRujukan->Name = L"txtRujukan";
			this->txtRujukan->Size = System::Drawing::Size(537, 29);
			this->txtRujukan->TabIndex = 3;
			// 
			// label10
			// 
			this->label10->AutoSize = true;
			this->label10->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.5F, System::Drawing::FontStyle::Bold));
			this->label10->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label10->Location = System::Drawing::Point(19, 165);
			this->label10->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label10->Name = L"label10";
			this->label10->Size = System::Drawing::Size(155, 20);
			this->label10->TabIndex = 3;
			this->label10->Text = L"Nomor Rujukan FKTP";
			// 
			// txtFaskes
			// 
			this->txtFaskes->BackColor = System::Drawing::Color::White;
			this->txtFaskes->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtFaskes->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtFaskes->Location = System::Drawing::Point(19, 121);
			this->txtFaskes->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtFaskes->Name = L"txtFaskes";
			this->txtFaskes->Size = System::Drawing::Size(537, 29);
			this->txtFaskes->TabIndex = 2;
			// 
			// label9
			// 
			this->label9->AutoSize = true;
			this->label9->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.5F, System::Drawing::FontStyle::Bold));
			this->label9->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label9->Location = System::Drawing::Point(19, 98);
			this->label9->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label9->Name = L"label9";
			this->label9->Size = System::Drawing::Size(260, 20);
			this->label9->TabIndex = 2;
			this->label9->Text = L"Faskes Tingkat 1 (Puskesmas / Klinik)";
			// 
			// cmbKelasBPJS
			// 
			this->cmbKelasBPJS->BackColor = System::Drawing::Color::White;
			this->cmbKelasBPJS->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbKelasBPJS->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->cmbKelasBPJS->FormattingEnabled = true;
			this->cmbKelasBPJS->Items->AddRange(gcnew cli::array< System::Object^  >(3) { L"Kelas 1", L"Kelas 2", L"Kelas 3" });
			this->cmbKelasBPJS->Location = System::Drawing::Point(325, 54);
			this->cmbKelasBPJS->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->cmbKelasBPJS->Name = L"cmbKelasBPJS";
			this->cmbKelasBPJS->Size = System::Drawing::Size(229, 27);
			this->cmbKelasBPJS->TabIndex = 1;
			// 
			// label11
			// 
			this->label11->AutoSize = true;
			this->label11->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.5F, System::Drawing::FontStyle::Bold));
			this->label11->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label11->Location = System::Drawing::Point(325, 32);
			this->label11->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label11->Name = L"label11";
			this->label11->Size = System::Drawing::Size(124, 20);
			this->label11->TabIndex = 1;
			this->label11->Text = L"Kelas Hak Rawat";
			// 
			// txtNoBPJS
			// 
			this->txtNoBPJS->BackColor = System::Drawing::Color::White;
			this->txtNoBPJS->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtNoBPJS->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtNoBPJS->Location = System::Drawing::Point(19, 54);
			this->txtNoBPJS->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtNoBPJS->MaxLength = 13;
			this->txtNoBPJS->Name = L"txtNoBPJS";
			this->txtNoBPJS->Size = System::Drawing::Size(290, 29);
			this->txtNoBPJS->TabIndex = 0;
			// 
			// label8
			// 
			this->label8->AutoSize = true;
			this->label8->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.5F, System::Drawing::FontStyle::Bold));
			this->label8->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label8->Location = System::Drawing::Point(19, 32);
			this->label8->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label8->Name = L"label8";
			this->label8->Size = System::Drawing::Size(175, 20);
			this->label8->TabIndex = 0;
			this->label8->Text = L"No. Kartu BPJS (13 Digit)";
			// 
			// rbBPJS
			// 
			this->rbBPJS->AutoSize = true;
			this->rbBPJS->Cursor = System::Windows::Forms::Cursors::Hand;
			this->rbBPJS->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.25F, System::Drawing::FontStyle::Bold));
			this->rbBPJS->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(118)),
				static_cast<System::Int32>(static_cast<System::Byte>(110)));
			this->rbBPJS->Location = System::Drawing::Point(301, 354);
			this->rbBPJS->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->rbBPJS->Name = L"rbBPJS";
			this->rbBPJS->Size = System::Drawing::Size(215, 25);
			this->rbBPJS->TabIndex = 9;
			this->rbBPJS->Text = L"BPJS Kesehatan (JKN-KIS)";
			this->rbBPJS->UseVisualStyleBackColor = true;
			this->rbBPJS->CheckedChanged += gcnew System::EventHandler(this, &PasienForm::rbBPJS_CheckedChanged);
			// 
			// rbUmum
			// 
			this->rbUmum->AutoSize = true;
			this->rbUmum->Checked = true;
			this->rbUmum->Cursor = System::Windows::Forms::Cursors::Hand;
			this->rbUmum->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.25F, System::Drawing::FontStyle::Bold));
			this->rbUmum->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)), static_cast<System::Int32>(static_cast<System::Byte>(41)),
				static_cast<System::Int32>(static_cast<System::Byte>(59)));
			this->rbUmum->Location = System::Drawing::Point(21, 354);
			this->rbUmum->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->rbUmum->Name = L"rbUmum";
			this->rbUmum->Size = System::Drawing::Size(202, 25);
			this->rbUmum->TabIndex = 8;
			this->rbUmum->TabStop = true;
			this->rbUmum->Text = L"Pasien Umum (Mandiri)";
			this->rbUmum->UseVisualStyleBackColor = true;
			// 
			// txtKeluhan
			// 
			this->txtKeluhan->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtKeluhan->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtKeluhan->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtKeluhan->Location = System::Drawing::Point(21, 308);
			this->txtKeluhan->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtKeluhan->Name = L"txtKeluhan";
			this->txtKeluhan->Size = System::Drawing::Size(577, 29);
			this->txtKeluhan->TabIndex = 7;
			// 
			// label7
			// 
			this->label7->AutoSize = true;
			this->label7->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label7->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label7->Location = System::Drawing::Point(21, 286);
			this->label7->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label7->Name = L"label7";
			this->label7->Size = System::Drawing::Size(117, 20);
			this->label7->TabIndex = 7;
			this->label7->Text = L"Keluhan Utama";
			// 
			// txtAlamat
			// 
			this->txtAlamat->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtAlamat->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtAlamat->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtAlamat->Location = System::Drawing::Point(21, 244);
			this->txtAlamat->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtAlamat->Name = L"txtAlamat";
			this->txtAlamat->Size = System::Drawing::Size(577, 29);
			this->txtAlamat->TabIndex = 6;
			// 
			// label5
			// 
			this->label5->AutoSize = true;
			this->label5->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label5->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label5->Location = System::Drawing::Point(21, 222);
			this->label5->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label5->Name = L"label5";
			this->label5->Size = System::Drawing::Size(117, 20);
			this->label5->TabIndex = 6;
			this->label5->Text = L"Alamat Domisili";
			// 
			// cmbPoli
			// 
			this->cmbPoli->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->cmbPoli->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbPoli->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->cmbPoli->FormattingEnabled = true;
			this->cmbPoli->Items->AddRange(gcnew cli::array< System::Object^  >(6) {
				L"Poli Umum", L"Poli Penyakit Dalam", L"Poli Anak",
					L"Poli Gigi & Mulut", L"Poli Kandungan", L"IGD"
			});
			this->cmbPoli->Location = System::Drawing::Point(315, 180);
			this->cmbPoli->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->cmbPoli->Name = L"cmbPoli";
			this->cmbPoli->Size = System::Drawing::Size(283, 27);
			this->cmbPoli->TabIndex = 5;
			// 
			// label6
			// 
			this->label6->AutoSize = true;
			this->label6->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label6->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label6->Location = System::Drawing::Point(315, 158);
			this->label6->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label6->Name = L"label6";
			this->label6->Size = System::Drawing::Size(86, 20);
			this->label6->TabIndex = 5;
			this->label6->Text = L"Poli Tujuan";
			// 
			// numUmur
			// 
			this->numUmur->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->numUmur->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->numUmur->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->numUmur->Location = System::Drawing::Point(168, 180);
			this->numUmur->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->numUmur->Maximum = System::Decimal(gcnew cli::array< System::Int32 >(4) { 150, 0, 0, 0 });
			this->numUmur->Name = L"numUmur";
			this->numUmur->Size = System::Drawing::Size(131, 29);
			this->numUmur->TabIndex = 4;
			// 
			// label4
			// 
			this->label4->AutoSize = true;
			this->label4->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label4->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label4->Location = System::Drawing::Point(168, 158);
			this->label4->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label4->Name = L"label4";
			this->label4->Size = System::Drawing::Size(88, 20);
			this->label4->TabIndex = 4;
			this->label4->Text = L"Umur (Thn)";
			// 
			// cmbJK
			// 
			this->cmbJK->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->cmbJK->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbJK->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->cmbJK->FormattingEnabled = true;
			this->cmbJK->Items->AddRange(gcnew cli::array< System::Object^  >(2) { L"L", L"P" });
			this->cmbJK->Location = System::Drawing::Point(21, 180);
			this->cmbJK->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->cmbJK->Name = L"cmbJK";
			this->cmbJK->Size = System::Drawing::Size(132, 27);
			this->cmbJK->TabIndex = 3;
			// 
			// label3
			// 
			this->label3->AutoSize = true;
			this->label3->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label3->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label3->Location = System::Drawing::Point(21, 158);
			this->label3->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label3->Name = L"label3";
			this->label3->Size = System::Drawing::Size(102, 20);
			this->label3->TabIndex = 3;
			this->label3->Text = L"Jenis Kelamin";
			// 
			// txtNama
			// 
			this->txtNama->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtNama->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtNama->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtNama->Location = System::Drawing::Point(315, 116);
			this->txtNama->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtNama->Name = L"txtNama";
			this->txtNama->Size = System::Drawing::Size(283, 29);
			this->txtNama->TabIndex = 2;
			// 
			// label2
			// 
			this->label2->AutoSize = true;
			this->label2->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label2->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label2->Location = System::Drawing::Point(315, 94);
			this->label2->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label2->Name = L"label2";
			this->label2->Size = System::Drawing::Size(164, 20);
			this->label2->TabIndex = 2;
			this->label2->Text = L"Nama Lengkap Pasien";
			// 
			// txtNIK
			// 
			this->txtNIK->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtNIK->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtNIK->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F));
			this->txtNIK->Location = System::Drawing::Point(21, 116);
			this->txtNIK->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtNIK->MaxLength = 16;
			this->txtNIK->Name = L"txtNIK";
			this->txtNIK->Size = System::Drawing::Size(277, 29);
			this->txtNIK->TabIndex = 1;
			// 
			// label1
			// 
			this->label1->AutoSize = true;
			this->label1->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.75F, System::Drawing::FontStyle::Bold));
			this->label1->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->label1->Location = System::Drawing::Point(21, 94);
			this->label1->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->label1->Name = L"label1";
			this->label1->Size = System::Drawing::Size(99, 20);
			this->label1->TabIndex = 1;
			this->label1->Text = L"NIK (16 Digit)";
			// 
			// pnlNoRMBadge
			// 
			this->pnlNoRMBadge->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(240)), static_cast<System::Int32>(static_cast<System::Byte>(253)),
				static_cast<System::Int32>(static_cast<System::Byte>(250)));
			this->pnlNoRMBadge->Controls->Add(this->lblNoRM);
			this->pnlNoRMBadge->Controls->Add(this->lblNoRMTitle);
			this->pnlNoRMBadge->Location = System::Drawing::Point(21, 37);
			this->pnlNoRMBadge->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlNoRMBadge->Name = L"pnlNoRMBadge";
			this->pnlNoRMBadge->Size = System::Drawing::Size(577, 44);
			this->pnlNoRMBadge->TabIndex = 0;
			// 
			// lblNoRM
			// 
			this->lblNoRM->AutoSize = true;
			this->lblNoRM->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->lblNoRM->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(13)), static_cast<System::Int32>(static_cast<System::Byte>(148)),
				static_cast<System::Int32>(static_cast<System::Byte>(136)));
			this->lblNoRM->Location = System::Drawing::Point(397, 10);
			this->lblNoRM->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblNoRM->Name = L"lblNoRM";
			this->lblNoRM->Size = System::Drawing::Size(154, 22);
			this->lblNoRM->TabIndex = 1;
			this->lblNoRM->Text = L"RM-2026-0001";
			// 
			// lblNoRMTitle
			// 
			this->lblNoRMTitle->AutoSize = true;
			this->lblNoRMTitle->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->lblNoRMTitle->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(118)),
				static_cast<System::Int32>(static_cast<System::Byte>(110)));
			this->lblNoRMTitle->Location = System::Drawing::Point(16, 12);
			this->lblNoRMTitle->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblNoRMTitle->Name = L"lblNoRMTitle";
			this->lblNoRMTitle->Size = System::Drawing::Size(197, 20);
			this->lblNoRMTitle->TabIndex = 0;
			this->lblNoRMTitle->Text = L"No. Rekam Medis Otomatis:";
			// 
			// groupBox2
			// 
			this->groupBox2->BackColor = System::Drawing::Color::White;
			this->groupBox2->Controls->Add(this->btnExport);
			this->groupBox2->Controls->Add(this->lblHintTable);
			this->groupBox2->Controls->Add(this->dgvPasien);
			this->groupBox2->Controls->Add(this->btnRefresh);
			this->groupBox2->Controls->Add(this->btnCari);
			this->groupBox2->Controls->Add(this->txtCari);
			this->groupBox2->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->groupBox2->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->groupBox2->Location = System::Drawing::Point(661, 89);
			this->groupBox2->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox2->Name = L"groupBox2";
			this->groupBox2->Padding = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox2->Size = System::Drawing::Size(968, 775);
			this->groupBox2->TabIndex = 2;
			this->groupBox2->TabStop = false;
			this->groupBox2->Text = L"  Data Rekam Medis & Riwayat Kunjungan Pasien  ";
			// 
			// btnExport
			// 
			this->btnExport->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(5)), static_cast<System::Int32>(static_cast<System::Byte>(150)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->btnExport->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnExport->FlatAppearance->BorderSize = 0;
			this->btnExport->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnExport->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnExport->ForeColor = System::Drawing::Color::White;
			this->btnExport->Location = System::Drawing::Point(696, 709);
			this->btnExport->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnExport->Name = L"btnExport";
			this->btnExport->Size = System::Drawing::Size(251, 47);
			this->btnExport->TabIndex = 5;
			this->btnExport->Text = L"Export ke Excel (.csv)";
			this->btnExport->UseVisualStyleBackColor = false;
			this->btnExport->Click += gcnew System::EventHandler(this, &PasienForm::btnExport_Click);
			// 
			// lblHintTable
			// 
			this->lblHintTable->AutoSize = true;
			this->lblHintTable->Font = (gcnew System::Drawing::Font(L"Segoe UI", 8.5F, System::Drawing::FontStyle::Italic));
			this->lblHintTable->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(100)), static_cast<System::Int32>(static_cast<System::Byte>(116)),
				static_cast<System::Int32>(static_cast<System::Byte>(139)));
			this->lblHintTable->Location = System::Drawing::Point(21, 722);
			this->lblHintTable->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblHintTable->Name = L"lblHintTable";
			this->lblHintTable->Size = System::Drawing::Size(577, 18);
			this->lblHintTable->TabIndex = 4;
			this->lblHintTable->Text = L"Tip: Klik salah satu baris tabel untuk memuat data ke formulir (Update / Hapus).";
			// 
			// dgvPasien
			// 
			this->dgvPasien->AllowUserToAddRows = false;
			this->dgvPasien->AllowUserToDeleteRows = false;
			this->dgvPasien->AllowUserToResizeRows = false;
			dataGridViewCellStyle1->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)),
				static_cast<System::Int32>(static_cast<System::Byte>(250)), static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->dgvPasien->AlternatingRowsDefaultCellStyle = dataGridViewCellStyle1;
			this->dgvPasien->AutoSizeColumnsMode = System::Windows::Forms::DataGridViewAutoSizeColumnsMode::AllCells;
			this->dgvPasien->BackgroundColor = System::Drawing::Color::White;
			this->dgvPasien->BorderStyle = System::Windows::Forms::BorderStyle::None;
			this->dgvPasien->CellBorderStyle = System::Windows::Forms::DataGridViewCellBorderStyle::SingleHorizontal;
			this->dgvPasien->ColumnHeadersBorderStyle = System::Windows::Forms::DataGridViewHeaderBorderStyle::None;
			dataGridViewCellStyle2->Alignment = System::Windows::Forms::DataGridViewContentAlignment::MiddleLeft;
			dataGridViewCellStyle2->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)), static_cast<System::Int32>(static_cast<System::Byte>(41)),
				static_cast<System::Int32>(static_cast<System::Byte>(59)));
			dataGridViewCellStyle2->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			dataGridViewCellStyle2->ForeColor = System::Drawing::Color::White;
			dataGridViewCellStyle2->SelectionBackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)),
				static_cast<System::Int32>(static_cast<System::Byte>(41)), static_cast<System::Int32>(static_cast<System::Byte>(59)));
			dataGridViewCellStyle2->SelectionForeColor = System::Drawing::Color::White;
			dataGridViewCellStyle2->WrapMode = System::Windows::Forms::DataGridViewTriState::True;
			this->dgvPasien->ColumnHeadersDefaultCellStyle = dataGridViewCellStyle2;
			this->dgvPasien->ColumnHeadersHeight = 36;
			this->dgvPasien->ColumnHeadersHeightSizeMode = System::Windows::Forms::DataGridViewColumnHeadersHeightSizeMode::DisableResizing;
			dataGridViewCellStyle3->Alignment = System::Windows::Forms::DataGridViewContentAlignment::MiddleLeft;
			dataGridViewCellStyle3->BackColor = System::Drawing::Color::White;
			dataGridViewCellStyle3->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			dataGridViewCellStyle3->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			dataGridViewCellStyle3->SelectionBackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(204)),
				static_cast<System::Int32>(static_cast<System::Byte>(251)), static_cast<System::Int32>(static_cast<System::Byte>(241)));
			dataGridViewCellStyle3->SelectionForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)),
				static_cast<System::Int32>(static_cast<System::Byte>(118)), static_cast<System::Int32>(static_cast<System::Byte>(110)));
			dataGridViewCellStyle3->WrapMode = System::Windows::Forms::DataGridViewTriState::False;
			this->dgvPasien->DefaultCellStyle = dataGridViewCellStyle3;
			this->dgvPasien->EnableHeadersVisualStyles = false;
			this->dgvPasien->GridColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(226)), static_cast<System::Int32>(static_cast<System::Byte>(232)),
				static_cast<System::Int32>(static_cast<System::Byte>(240)));
			this->dgvPasien->Location = System::Drawing::Point(21, 89);
			this->dgvPasien->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->dgvPasien->MultiSelect = false;
			this->dgvPasien->Name = L"dgvPasien";
			this->dgvPasien->ReadOnly = true;
			this->dgvPasien->RowHeadersVisible = false;
			this->dgvPasien->RowHeadersWidth = 51;
			this->dgvPasien->RowTemplate->Height = 32;
			this->dgvPasien->SelectionMode = System::Windows::Forms::DataGridViewSelectionMode::FullRowSelect;
			this->dgvPasien->Size = System::Drawing::Size(925, 606);
			this->dgvPasien->TabIndex = 3;
			this->dgvPasien->CellClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PasienForm::dgvPasien_CellClick);
			this->dgvPasien->CellContentClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PasienForm::dgvPasien_CellContentClick);
			// 
			// btnRefresh
			// 
			this->btnRefresh->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(226)), static_cast<System::Int32>(static_cast<System::Byte>(232)),
				static_cast<System::Int32>(static_cast<System::Byte>(240)));
			this->btnRefresh->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnRefresh->FlatAppearance->BorderSize = 0;
			this->btnRefresh->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnRefresh->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->btnRefresh->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)), static_cast<System::Int32>(static_cast<System::Byte>(41)),
				static_cast<System::Int32>(static_cast<System::Byte>(59)));
			this->btnRefresh->Location = System::Drawing::Point(757, 38);
			this->btnRefresh->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnRefresh->Name = L"btnRefresh";
			this->btnRefresh->Size = System::Drawing::Size(189, 34);
			this->btnRefresh->TabIndex = 2;
			this->btnRefresh->Text = L"Tampilkan Semua";
			this->btnRefresh->UseVisualStyleBackColor = false;
			this->btnRefresh->Click += gcnew System::EventHandler(this, &PasienForm::btnRefresh_Click);
			// 
			// btnCari
			// 
			this->btnCari->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->btnCari->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnCari->FlatAppearance->BorderSize = 0;
			this->btnCari->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnCari->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9, System::Drawing::FontStyle::Bold));
			this->btnCari->ForeColor = System::Drawing::Color::White;
			this->btnCari->Location = System::Drawing::Point(621, 38);
			this->btnCari->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnCari->Name = L"btnCari";
			this->btnCari->Size = System::Drawing::Size(125, 34);
			this->btnCari->TabIndex = 1;
			this->btnCari->Text = L"Cari";
			this->btnCari->UseVisualStyleBackColor = false;
			this->btnCari->Click += gcnew System::EventHandler(this, &PasienForm::btnCari_Click);
			// 
			// txtCari
			// 
			this->txtCari->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtCari->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtCari->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F));
			this->txtCari->Location = System::Drawing::Point(21, 39);
			this->txtCari->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtCari->Name = L"txtCari";
			this->txtCari->Size = System::Drawing::Size(589, 29);
			this->txtCari->TabIndex = 0;
			// 
			// PasienForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(241)), static_cast<System::Int32>(static_cast<System::Byte>(245)),
				static_cast<System::Int32>(static_cast<System::Byte>(249)));
			this->ClientSize = System::Drawing::Size(1653, 886);
			this->Controls->Add(this->groupBox2);
			this->Controls->Add(this->groupBox1);
			this->Controls->Add(this->pnlTopBar);
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->Name = L"PasienForm";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterScreen;
			this->Text = L"SIMRS - Pelayanan & Rekam Medis Pasien";
			this->Load += gcnew System::EventHandler(this, &PasienForm::PasienForm_Load);
			this->pnlTopBar->ResumeLayout(false);
			this->pnlTopBar->PerformLayout();
			this->groupBox1->ResumeLayout(false);
			this->groupBox1->PerformLayout();
			this->grpBPJS->ResumeLayout(false);
			this->grpBPJS->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numUmur))->EndInit();
			this->pnlNoRMBadge->ResumeLayout(false);
			this->pnlNoRMBadge->PerformLayout();
			this->groupBox2->ResumeLayout(false);
			this->groupBox2->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPasien))->EndInit();
			this->ResumeLayout(false);

		}
#pragma endregion

	private: System::Void dgvPasien_CellContentClick(System::Object^ sender, System::Windows::Forms::DataGridViewCellEventArgs^ e) {
	}
	};
}