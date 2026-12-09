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

	/// <summary>
	/// Summary for PasienForm
	/// </summary>
	public ref class PasienForm : public System::Windows::Forms::Form
	{
	private:
		String^ namaPetugasAktif;
	private: System::Windows::Forms::GroupBox^ groupBox2;
		   String^ rolePetugasAktif;

	public:
		PasienForm(String^ namaPetugas, String^ rolePetugas)
		{
			InitializeComponent();
			namaPetugasAktif = namaPetugas;
			rolePetugasAktif = rolePetugas;
			lblPetugas->Text = "Petugas: " + namaPetugasAktif + " (" + rolePetugasAktif + ")";
		}

	private:
		// Membuat No. RM otomatis (RM-2026-XXXX)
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

		// Memuat data dari MySQL ke DataGridView
		void loadDataPasien(String^ keyword) {
			dgvPasien->Columns->Clear();
			dgvPasien->Rows->Clear();

			array<String^>^ headers = {
				"No. RM", "NIK", "Nama Pasien", "L/P", "Umur", "Alamat",
				"Layanan", "No. BPJS", "Kelas", "Faskes 1", "No. Rujukan",
				"Poli Tujuan", "Keluhan", "Petugas"
			};
			for each (String ^ h in headers) {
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

		   // Klik baris tabel otomatis mengisi kolom input untuk mempermudah Update / Delete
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
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~PasienForm()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::Label^ lblPetugas;
	private: System::Windows::Forms::Label^ lblNoRM;
	private: System::Windows::Forms::TextBox^ txtNIK;
	private: System::Windows::Forms::TextBox^ txtNama;
	private: System::Windows::Forms::ComboBox^ cmbJK;
	private: System::Windows::Forms::NumericUpDown^ numUmur;
	private: System::Windows::Forms::TextBox^ txtAlamat;
	private: System::Windows::Forms::ComboBox^ cmbPoli;
	private: System::Windows::Forms::TextBox^ txtKeluhan;
	private: System::Windows::Forms::RadioButton^ rbUmum;
	private: System::Windows::Forms::RadioButton^ rbBPJS;
	private: System::Windows::Forms::GroupBox^ groupBox1;
	private: System::Windows::Forms::GroupBox^ grpBPJS;
	private: System::Windows::Forms::ComboBox^ cmbKelasBPJS;



	private: System::Windows::Forms::TextBox^ txtNoBPJS;
	private: System::Windows::Forms::TextBox^ txtFaskes;
	private: System::Windows::Forms::Label^ label1;
	private: System::Windows::Forms::TextBox^ txtRujukan;
	private: System::Windows::Forms::Label^ label7;
	private: System::Windows::Forms::Label^ label6;
	private: System::Windows::Forms::Label^ label5;
	private: System::Windows::Forms::Label^ label4;
	private: System::Windows::Forms::Label^ label3;
	private: System::Windows::Forms::Label^ label2;
	private: System::Windows::Forms::Label^ label10;
	private: System::Windows::Forms::Label^ label9;
	private: System::Windows::Forms::Label^ label8;
	private: System::Windows::Forms::Label^ label11;
	private: System::Windows::Forms::Button^ btnTambah;
	private: System::Windows::Forms::Button^ btnUpdate;
	private: System::Windows::Forms::Button^ btnHapus;
	private: System::Windows::Forms::Button^ btnReset;
	private: System::Windows::Forms::DataGridView^ dgvPasien;

	private: System::Windows::Forms::TextBox^ txtCari;
	private: System::Windows::Forms::Button^ btnCari;
	private: System::Windows::Forms::Button^ btnRefresh;
	private: System::Windows::Forms::Button^ btnExport;
	private: System::Windows::Forms::Button^ btnLogout;







	protected:


	private:
		/// <summary>
		/// Required designer variable.
		/// </summary>
		System::ComponentModel::Container ^components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->lblPetugas = (gcnew System::Windows::Forms::Label());
			this->lblNoRM = (gcnew System::Windows::Forms::Label());
			this->txtNIK = (gcnew System::Windows::Forms::TextBox());
			this->txtNama = (gcnew System::Windows::Forms::TextBox());
			this->cmbJK = (gcnew System::Windows::Forms::ComboBox());
			this->numUmur = (gcnew System::Windows::Forms::NumericUpDown());
			this->txtAlamat = (gcnew System::Windows::Forms::TextBox());
			this->cmbPoli = (gcnew System::Windows::Forms::ComboBox());
			this->txtKeluhan = (gcnew System::Windows::Forms::TextBox());
			this->rbUmum = (gcnew System::Windows::Forms::RadioButton());
			this->rbBPJS = (gcnew System::Windows::Forms::RadioButton());
			this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
			this->btnHapus = (gcnew System::Windows::Forms::Button());
			this->btnReset = (gcnew System::Windows::Forms::Button());
			this->grpBPJS = (gcnew System::Windows::Forms::GroupBox());
			this->label11 = (gcnew System::Windows::Forms::Label());
			this->label10 = (gcnew System::Windows::Forms::Label());
			this->label9 = (gcnew System::Windows::Forms::Label());
			this->label8 = (gcnew System::Windows::Forms::Label());
			this->txtRujukan = (gcnew System::Windows::Forms::TextBox());
			this->txtFaskes = (gcnew System::Windows::Forms::TextBox());
			this->cmbKelasBPJS = (gcnew System::Windows::Forms::ComboBox());
			this->txtNoBPJS = (gcnew System::Windows::Forms::TextBox());
			this->label7 = (gcnew System::Windows::Forms::Label());
			this->btnTambah = (gcnew System::Windows::Forms::Button());
			this->btnUpdate = (gcnew System::Windows::Forms::Button());
			this->label6 = (gcnew System::Windows::Forms::Label());
			this->label5 = (gcnew System::Windows::Forms::Label());
			this->label4 = (gcnew System::Windows::Forms::Label());
			this->label3 = (gcnew System::Windows::Forms::Label());
			this->label2 = (gcnew System::Windows::Forms::Label());
			this->label1 = (gcnew System::Windows::Forms::Label());
			this->dgvPasien = (gcnew System::Windows::Forms::DataGridView());
			this->txtCari = (gcnew System::Windows::Forms::TextBox());
			this->btnCari = (gcnew System::Windows::Forms::Button());
			this->btnRefresh = (gcnew System::Windows::Forms::Button());
			this->btnExport = (gcnew System::Windows::Forms::Button());
			this->btnLogout = (gcnew System::Windows::Forms::Button());
			this->groupBox2 = (gcnew System::Windows::Forms::GroupBox());
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numUmur))->BeginInit();
			this->groupBox1->SuspendLayout();
			this->grpBPJS->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPasien))->BeginInit();
			this->groupBox2->SuspendLayout();
			this->SuspendLayout();
			// 
			// lblPetugas
			// 
			this->lblPetugas->AutoSize = true;
			this->lblPetugas->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblPetugas->Location = System::Drawing::Point(11, 55);
			this->lblPetugas->Name = L"lblPetugas";
			this->lblPetugas->Size = System::Drawing::Size(148, 21);
			this->lblPetugas->TabIndex = 0;
			this->lblPetugas->Text = L"Petugas Aktif: - ";
			// 
			// lblNoRM
			// 
			this->lblNoRM->AutoSize = true;
			this->lblNoRM->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.8F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblNoRM->ForeColor = System::Drawing::Color::Blue;
			this->lblNoRM->Location = System::Drawing::Point(11, 76);
			this->lblNoRM->Name = L"lblNoRM";
			this->lblNoRM->Size = System::Drawing::Size(143, 22);
			this->lblNoRM->TabIndex = 1;
			this->lblNoRM->Text = L"RM-2026-0001";
			// 
			// txtNIK
			// 
			this->txtNIK->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtNIK->Location = System::Drawing::Point(91, 101);
			this->txtNIK->MaxLength = 16;
			this->txtNIK->Name = L"txtNIK";
			this->txtNIK->Size = System::Drawing::Size(419, 28);
			this->txtNIK->TabIndex = 2;
			// 
			// txtNama
			// 
			this->txtNama->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtNama->Location = System::Drawing::Point(91, 135);
			this->txtNama->Name = L"txtNama";
			this->txtNama->Size = System::Drawing::Size(419, 28);
			this->txtNama->TabIndex = 3;
			// 
			// cmbJK
			// 
			this->cmbJK->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbJK->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->cmbJK->FormattingEnabled = true;
			this->cmbJK->Items->AddRange(gcnew cli::array< System::Object^  >(2) { L"L", L"P" });
			this->cmbJK->Location = System::Drawing::Point(15, 190);
			this->cmbJK->Name = L"cmbJK";
			this->cmbJK->Size = System::Drawing::Size(104, 29);
			this->cmbJK->TabIndex = 4;
			// 
			// numUmur
			// 
			this->numUmur->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->numUmur->Location = System::Drawing::Point(255, 190);
			this->numUmur->Maximum = System::Decimal(gcnew cli::array< System::Int32 >(4) { 130, 0, 0, 0 });
			this->numUmur->Name = L"numUmur";
			this->numUmur->Size = System::Drawing::Size(94, 28);
			this->numUmur->TabIndex = 5;
			// 
			// txtAlamat
			// 
			this->txtAlamat->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtAlamat->Location = System::Drawing::Point(91, 225);
			this->txtAlamat->Name = L"txtAlamat";
			this->txtAlamat->Size = System::Drawing::Size(419, 28);
			this->txtAlamat->TabIndex = 6;
			// 
			// cmbPoli
			// 
			this->cmbPoli->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbPoli->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->cmbPoli->FormattingEnabled = true;
			this->cmbPoli->Items->AddRange(gcnew cli::array< System::Object^  >(6) {
				L"Poli Umum", L"Poli Penyakit Dalam", L"Poli Anak",
					L"Poli Gigi & Mulut", L"Poli Kandungan", L"IGD"
			});
			this->cmbPoli->Location = System::Drawing::Point(91, 259);
			this->cmbPoli->Name = L"cmbPoli";
			this->cmbPoli->Size = System::Drawing::Size(419, 29);
			this->cmbPoli->TabIndex = 7;
			// 
			// txtKeluhan
			// 
			this->txtKeluhan->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtKeluhan->Location = System::Drawing::Point(91, 294);
			this->txtKeluhan->Name = L"txtKeluhan";
			this->txtKeluhan->Size = System::Drawing::Size(419, 28);
			this->txtKeluhan->TabIndex = 8;
			// 
			// rbUmum
			// 
			this->rbUmum->AutoSize = true;
			this->rbUmum->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->rbUmum->Location = System::Drawing::Point(19, 328);
			this->rbUmum->Name = L"rbUmum";
			this->rbUmum->Size = System::Drawing::Size(205, 25);
			this->rbUmum->TabIndex = 9;
			this->rbUmum->TabStop = true;
			this->rbUmum->Text = L"Pasien Umum (Mandiri)";
			this->rbUmum->UseVisualStyleBackColor = true;
			// 
			// rbBPJS
			// 
			this->rbBPJS->AutoSize = true;
			this->rbBPJS->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->rbBPJS->Location = System::Drawing::Point(255, 328);
			this->rbBPJS->Name = L"rbBPJS";
			this->rbBPJS->Size = System::Drawing::Size(227, 25);
			this->rbBPJS->TabIndex = 10;
			this->rbBPJS->TabStop = true;
			this->rbBPJS->Text = L"BPJS Kesehatan (JKN-KIS)";
			this->rbBPJS->UseVisualStyleBackColor = true;
			this->rbBPJS->CheckedChanged += gcnew System::EventHandler(this, &PasienForm::rbBPJS_CheckedChanged);
			// 
			// groupBox1
			// 
			this->groupBox1->Controls->Add(this->btnHapus);
			this->groupBox1->Controls->Add(this->btnReset);
			this->groupBox1->Controls->Add(this->grpBPJS);
			this->groupBox1->Controls->Add(this->label7);
			this->groupBox1->Controls->Add(this->btnTambah);
			this->groupBox1->Controls->Add(this->btnUpdate);
			this->groupBox1->Controls->Add(this->label6);
			this->groupBox1->Controls->Add(this->label5);
			this->groupBox1->Controls->Add(this->label4);
			this->groupBox1->Controls->Add(this->label3);
			this->groupBox1->Controls->Add(this->label2);
			this->groupBox1->Controls->Add(this->label1);
			this->groupBox1->Controls->Add(this->lblPetugas);
			this->groupBox1->Controls->Add(this->rbBPJS);
			this->groupBox1->Controls->Add(this->lblNoRM);
			this->groupBox1->Controls->Add(this->rbUmum);
			this->groupBox1->Controls->Add(this->txtNIK);
			this->groupBox1->Controls->Add(this->txtKeluhan);
			this->groupBox1->Controls->Add(this->txtNama);
			this->groupBox1->Controls->Add(this->cmbPoli);
			this->groupBox1->Controls->Add(this->cmbJK);
			this->groupBox1->Controls->Add(this->txtAlamat);
			this->groupBox1->Controls->Add(this->numUmur);
			this->groupBox1->Font = (gcnew System::Drawing::Font(L"Tahoma", 12, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->groupBox1->Location = System::Drawing::Point(2, 4);
			this->groupBox1->Name = L"groupBox1";
			this->groupBox1->Size = System::Drawing::Size(519, 603);
			this->groupBox1->TabIndex = 11;
			this->groupBox1->TabStop = false;
			this->groupBox1->Text = L"Biodata & Jenis Layanan";
			// 
			// btnHapus
			// 
			this->btnHapus->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnHapus->Location = System::Drawing::Point(403, 559);
			this->btnHapus->Name = L"btnHapus";
			this->btnHapus->Size = System::Drawing::Size(107, 38);
			this->btnHapus->TabIndex = 14;
			this->btnHapus->Text = L"Hapus Data";
			this->btnHapus->UseVisualStyleBackColor = true;
			this->btnHapus->Click += gcnew System::EventHandler(this, &PasienForm::btnHapus_Click);
			// 
			// btnReset
			// 
			this->btnReset->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnReset->Location = System::Drawing::Point(284, 559);
			this->btnReset->Name = L"btnReset";
			this->btnReset->Size = System::Drawing::Size(113, 38);
			this->btnReset->TabIndex = 15;
			this->btnReset->Text = L"Reset Form";
			this->btnReset->UseVisualStyleBackColor = true;
			this->btnReset->Click += gcnew System::EventHandler(this, &PasienForm::btnReset_Click);
			// 
			// grpBPJS
			// 
			this->grpBPJS->Controls->Add(this->label11);
			this->grpBPJS->Controls->Add(this->label10);
			this->grpBPJS->Controls->Add(this->label9);
			this->grpBPJS->Controls->Add(this->label8);
			this->grpBPJS->Controls->Add(this->txtRujukan);
			this->grpBPJS->Controls->Add(this->txtFaskes);
			this->grpBPJS->Controls->Add(this->cmbKelasBPJS);
			this->grpBPJS->Controls->Add(this->txtNoBPJS);
			this->grpBPJS->Enabled = false;
			this->grpBPJS->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->grpBPJS->Location = System::Drawing::Point(6, 359);
			this->grpBPJS->Name = L"grpBPJS";
			this->grpBPJS->Size = System::Drawing::Size(366, 194);
			this->grpBPJS->TabIndex = 12;
			this->grpBPJS->TabStop = false;
			this->grpBPJS->Text = L"Kelengkapan BPJS Kesehatan";
			// 
			// label11
			// 
			this->label11->AutoSize = true;
			this->label11->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label11->Location = System::Drawing::Point(17, 79);
			this->label11->Name = L"label11";
			this->label11->Size = System::Drawing::Size(90, 21);
			this->label11->TabIndex = 15;
			this->label11->Text = L"Kelas BPJS";
			// 
			// label10
			// 
			this->label10->AutoSize = true;
			this->label10->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label10->Location = System::Drawing::Point(17, 158);
			this->label10->Name = L"label10";
			this->label10->Size = System::Drawing::Size(70, 21);
			this->label10->TabIndex = 14;
			this->label10->Text = L"Rujukan";
			// 
			// label9
			// 
			this->label9->AutoSize = true;
			this->label9->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label9->Location = System::Drawing::Point(17, 120);
			this->label9->Name = L"label9";
			this->label9->Size = System::Drawing::Size(61, 21);
			this->label9->TabIndex = 13;
			this->label9->Text = L"Faskes";
			// 
			// label8
			// 
			this->label8->AutoSize = true;
			this->label8->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label8->Location = System::Drawing::Point(17, 48);
			this->label8->Name = L"label8";
			this->label8->Size = System::Drawing::Size(70, 21);
			this->label8->TabIndex = 12;
			this->label8->Text = L"No BPJS";
			// 
			// txtRujukan
			// 
			this->txtRujukan->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtRujukan->Location = System::Drawing::Point(113, 151);
			this->txtRujukan->Name = L"txtRujukan";
			this->txtRujukan->Size = System::Drawing::Size(242, 28);
			this->txtRujukan->TabIndex = 8;
			// 
			// txtFaskes
			// 
			this->txtFaskes->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtFaskes->Location = System::Drawing::Point(113, 117);
			this->txtFaskes->Name = L"txtFaskes";
			this->txtFaskes->Size = System::Drawing::Size(242, 28);
			this->txtFaskes->TabIndex = 7;
			// 
			// cmbKelasBPJS
			// 
			this->cmbKelasBPJS->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbKelasBPJS->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->cmbKelasBPJS->FormattingEnabled = true;
			this->cmbKelasBPJS->Items->AddRange(gcnew cli::array< System::Object^  >(6) {
				L"Kelas 1", L"Kelas 2", L"Kelas 3", L"Kelas 1, ",
					L"Kelas 2, ", L"Kelas 3"
			});
			this->cmbKelasBPJS->Location = System::Drawing::Point(113, 79);
			this->cmbKelasBPJS->Name = L"cmbKelasBPJS";
			this->cmbKelasBPJS->Size = System::Drawing::Size(242, 29);
			this->cmbKelasBPJS->TabIndex = 6;
			// 
			// txtNoBPJS
			// 
			this->txtNoBPJS->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtNoBPJS->Location = System::Drawing::Point(113, 45);
			this->txtNoBPJS->MaxLength = 13;
			this->txtNoBPJS->Name = L"txtNoBPJS";
			this->txtNoBPJS->Size = System::Drawing::Size(242, 28);
			this->txtNoBPJS->TabIndex = 3;
			// 
			// label7
			// 
			this->label7->AutoSize = true;
			this->label7->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label7->Location = System::Drawing::Point(15, 297);
			this->label7->Name = L"label7";
			this->label7->Size = System::Drawing::Size(69, 21);
			this->label7->TabIndex = 17;
			this->label7->Text = L"Keluhan";
			// 
			// btnTambah
			// 
			this->btnTambah->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnTambah->Location = System::Drawing::Point(6, 559);
			this->btnTambah->Name = L"btnTambah";
			this->btnTambah->Size = System::Drawing::Size(132, 38);
			this->btnTambah->TabIndex = 12;
			this->btnTambah->Text = L"Tambah Pasien";
			this->btnTambah->UseVisualStyleBackColor = true;
			this->btnTambah->Click += gcnew System::EventHandler(this, &PasienForm::btnTambah_Click);
			// 
			// btnUpdate
			// 
			this->btnUpdate->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnUpdate->Location = System::Drawing::Point(144, 559);
			this->btnUpdate->Name = L"btnUpdate";
			this->btnUpdate->Size = System::Drawing::Size(134, 38);
			this->btnUpdate->TabIndex = 13;
			this->btnUpdate->Text = L"Update Data";
			this->btnUpdate->UseVisualStyleBackColor = true;
			this->btnUpdate->Click += gcnew System::EventHandler(this, &PasienForm::btnUpdate_Click);
			// 
			// label6
			// 
			this->label6->AutoSize = true;
			this->label6->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label6->Location = System::Drawing::Point(11, 262);
			this->label6->Name = L"label6";
			this->label6->Size = System::Drawing::Size(36, 21);
			this->label6->TabIndex = 16;
			this->label6->Text = L"Poli";
			// 
			// label5
			// 
			this->label5->AutoSize = true;
			this->label5->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label5->Location = System::Drawing::Point(11, 228);
			this->label5->Name = L"label5";
			this->label5->Size = System::Drawing::Size(63, 21);
			this->label5->TabIndex = 15;
			this->label5->Text = L"Alamat";
			// 
			// label4
			// 
			this->label4->AutoSize = true;
			this->label4->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label4->Location = System::Drawing::Point(251, 166);
			this->label4->Name = L"label4";
			this->label4->Size = System::Drawing::Size(50, 21);
			this->label4->TabIndex = 14;
			this->label4->Text = L"Umur";
			// 
			// label3
			// 
			this->label3->AutoSize = true;
			this->label3->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label3->Location = System::Drawing::Point(11, 166);
			this->label3->Name = L"label3";
			this->label3->Size = System::Drawing::Size(111, 21);
			this->label3->TabIndex = 13;
			this->label3->Text = L"Jenis Kelamin";
			// 
			// label2
			// 
			this->label2->AutoSize = true;
			this->label2->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label2->Location = System::Drawing::Point(11, 138);
			this->label2->Name = L"label2";
			this->label2->Size = System::Drawing::Size(53, 21);
			this->label2->TabIndex = 12;
			this->label2->Text = L"Nama";
			// 
			// label1
			// 
			this->label1->AutoSize = true;
			this->label1->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label1->Location = System::Drawing::Point(11, 104);
			this->label1->Name = L"label1";
			this->label1->Size = System::Drawing::Size(37, 21);
			this->label1->TabIndex = 11;
			this->label1->Text = L"NIK";
			// 
			// dgvPasien
			// 
			this->dgvPasien->AllowUserToAddRows = false;
			this->dgvPasien->AutoSizeColumnsMode = System::Windows::Forms::DataGridViewAutoSizeColumnsMode::AllCells;
			this->dgvPasien->ColumnHeadersHeightSizeMode = System::Windows::Forms::DataGridViewColumnHeadersHeightSizeMode::AutoSize;
			this->dgvPasien->Location = System::Drawing::Point(17, 111);
			this->dgvPasien->Name = L"dgvPasien";
			this->dgvPasien->ReadOnly = true;
			this->dgvPasien->RowHeadersWidth = 51;
			this->dgvPasien->RowTemplate->Height = 24;
			this->dgvPasien->SelectionMode = System::Windows::Forms::DataGridViewSelectionMode::FullRowSelect;
			this->dgvPasien->Size = System::Drawing::Size(560, 434);
			this->dgvPasien->TabIndex = 12;
			this->dgvPasien->CellClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PasienForm::dgvPasien_CellClick);
			this->dgvPasien->CellContentClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PasienForm::dgvPasien_CellContentClick);
			// 
			// txtCari
			// 
			this->txtCari->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtCari->Location = System::Drawing::Point(103, 43);
			this->txtCari->MaxLength = 16;
			this->txtCari->Name = L"txtCari";
			this->txtCari->Size = System::Drawing::Size(436, 28);
			this->txtCari->TabIndex = 13;
			// 
			// btnCari
			// 
			this->btnCari->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnCari->Location = System::Drawing::Point(17, 43);
			this->btnCari->Name = L"btnCari";
			this->btnCari->Size = System::Drawing::Size(67, 28);
			this->btnCari->TabIndex = 19;
			this->btnCari->Text = L"Cari";
			this->btnCari->UseVisualStyleBackColor = true;
			this->btnCari->Click += gcnew System::EventHandler(this, &PasienForm::btnCari_Click);
			// 
			// btnRefresh
			// 
			this->btnRefresh->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnRefresh->Location = System::Drawing::Point(199, 77);
			this->btnRefresh->Name = L"btnRefresh";
			this->btnRefresh->Size = System::Drawing::Size(154, 28);
			this->btnRefresh->TabIndex = 20;
			this->btnRefresh->Text = L"Tampilkan Semua";
			this->btnRefresh->UseVisualStyleBackColor = true;
			this->btnRefresh->Click += gcnew System::EventHandler(this, &PasienForm::btnRefresh_Click);
			// 
			// btnExport
			// 
			this->btnExport->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnExport->Location = System::Drawing::Point(17, 551);
			this->btnExport->Name = L"btnExport";
			this->btnExport->Size = System::Drawing::Size(188, 38);
			this->btnExport->TabIndex = 21;
			this->btnExport->Text = L"Export ke Excel (.csv)";
			this->btnExport->UseVisualStyleBackColor = true;
			this->btnExport->Click += gcnew System::EventHandler(this, &PasienForm::btnExport_Click);
			// 
			// btnLogout
			// 
			this->btnLogout->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnLogout->Location = System::Drawing::Point(445, 551);
			this->btnLogout->Name = L"btnLogout";
			this->btnLogout->Size = System::Drawing::Size(132, 38);
			this->btnLogout->TabIndex = 22;
			this->btnLogout->Text = L"Logout";
			this->btnLogout->UseVisualStyleBackColor = true;
			this->btnLogout->Click += gcnew System::EventHandler(this, &PasienForm::btnLogout_Click);
			// 
			// groupBox2
			// 
			this->groupBox2->Controls->Add(this->txtCari);
			this->groupBox2->Controls->Add(this->btnLogout);
			this->groupBox2->Controls->Add(this->btnRefresh);
			this->groupBox2->Controls->Add(this->btnExport);
			this->groupBox2->Controls->Add(this->dgvPasien);
			this->groupBox2->Controls->Add(this->btnCari);
			this->groupBox2->Font = (gcnew System::Drawing::Font(L"Tahoma", 12, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->groupBox2->Location = System::Drawing::Point(528, 12);
			this->groupBox2->Name = L"groupBox2";
			this->groupBox2->Size = System::Drawing::Size(592, 595);
			this->groupBox2->TabIndex = 23;
			this->groupBox2->TabStop = false;
			this->groupBox2->Text = L"Tabel Daftar Pasien & Export";
			// 
			// PasienForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(1132, 619);
			this->Controls->Add(this->groupBox2);
			this->Controls->Add(this->groupBox1);
			this->Name = L"PasienForm";
			this->Text = L"PasienForm";
			this->Load += gcnew System::EventHandler(this, &PasienForm::PasienForm_Load);
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numUmur))->EndInit();
			this->groupBox1->ResumeLayout(false);
			this->groupBox1->PerformLayout();
			this->grpBPJS->ResumeLayout(false);
			this->grpBPJS->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPasien))->EndInit();
			this->groupBox2->ResumeLayout(false);
			this->groupBox2->PerformLayout();
			this->ResumeLayout(false);

		}
#pragma endregion
private: System::Void dgvPasien_CellContentClick(System::Object^ sender, System::Windows::Forms::DataGridViewCellEventArgs^ e) {
}
};
}