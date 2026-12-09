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

	public ref class PetugasForm : public System::Windows::Forms::Form
	{
	private:
		int adminIdAktif;
		String^ namaAdminAktif;
		int selectedUserId;

	public:
		PetugasForm(int adminId, String^ namaAdmin)
		{
			InitializeComponent();
			adminIdAktif = adminId;
			namaAdminAktif = namaAdmin;
			selectedUserId = -1;
			lblAdmin->Text = "Super Admin: " + namaAdminAktif + "  |  ID: " + adminIdAktif;
		}

	private:
		void loadDataPetugas() {
			dgvPetugas->Columns->Clear();
			dgvPetugas->Rows->Clear();

			array<String^>^ headers = { "ID", "Nama Lengkap", "Username", "Role / Jabatan" };
			for each(String ^ h in headers) {
				dgvPetugas->Columns->Add(h, h);
			}

			MYSQL* conn = connectDatabase();
			if (!conn) return;

			std::string query = "SELECT id, nama_lengkap, username, role FROM users ORDER BY id ASC";
			if (mysql_query(conn, query.c_str()) == 0) {
				MYSQL_RES* res = mysql_store_result(conn);
				if (res) {
					MYSQL_ROW row;
					while ((row = mysql_fetch_row(res))) {
						array<String^>^ baris = gcnew array<String^>(4);
						for (int i = 0; i < 4; i++) {
							baris[i] = row[i] ? gcnew String(row[i]) : "-";
						}
						dgvPetugas->Rows->Add(baris);
					}
					mysql_free_result(res);
				}
			}
			mysql_close(conn);
		}

		void resetFormPetugas() {
			selectedUserId = -1;
			lblIdTarget->Text = "ID Target Petugas: (Akun Baru)";
			txtNama->Clear();
			txtUsername->Clear();
			txtPassword->Clear();
			if (cmbRole->Items->Count > 0) cmbRole->SelectedIndex = 0;
		}

		bool cekUsernameTerpakai(MYSQL* conn, const std::string& safeUname, int excludeId) {
			std::string q = "SELECT id FROM users WHERE username = '" + safeUname + "'";
			if (excludeId > 0) {
				q += " AND id != " + std::to_string(excludeId);
			}
			q += " LIMIT 1";

			if (mysql_query(conn, q.c_str()) == 0) {
				MYSQL_RES* res = mysql_store_result(conn);
				if (res) {
					bool ada = (mysql_num_rows(res) > 0);
					mysql_free_result(res);
					return ada;
				}
			}
			return false;
		}

	private: System::Void PetugasForm_Load(System::Object^ sender, System::EventArgs^ e) {
		resetFormPetugas();
		loadDataPetugas();
	}

	private: System::Void chkShowPass_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		txtPassword->PasswordChar = chkShowPass->Checked ? '\0' : '*';
	}

	private: System::Void dgvPetugas_CellClick(System::Object^ sender, System::Windows::Forms::DataGridViewCellEventArgs^ e) {
		if (e->RowIndex < 0) return;
		DataGridViewRow^ r = dgvPetugas->Rows[e->RowIndex];
		selectedUserId = System::Convert::ToInt32(r->Cells[0]->Value);
		lblIdTarget->Text = "ID Target Petugas: #" + selectedUserId.ToString();
		txtNama->Text = r->Cells[1]->Value->ToString();
		txtUsername->Text = r->Cells[2]->Value->ToString();
		cmbRole->Text = r->Cells[3]->Value->ToString();
		txtPassword->Clear();
	}

	private: System::Void btnTambah_Click(System::Object^ sender, System::EventArgs^ e) {
		if (System::String::IsNullOrWhiteSpace(txtNama->Text) ||
			System::String::IsNullOrWhiteSpace(txtUsername->Text) ||
			System::String::IsNullOrWhiteSpace(txtPassword->Text)) {
			MessageBox::Show("Nama Lengkap, Username, dan Password wajib diisi untuk akun baru!",
				"Validasi", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}

		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string nama = escapeString(conn, msclr::interop::marshal_as<std::string>(txtNama->Text));
		std::string uname = escapeString(conn, msclr::interop::marshal_as<std::string>(txtUsername->Text));
		std::string rawPass = msclr::interop::marshal_as<std::string>(txtPassword->Text);
		std::string hashedPass = sha256(rawPass);
		std::string role = escapeString(conn, msclr::interop::marshal_as<std::string>(cmbRole->Text));

		if (cekUsernameTerpakai(conn, uname, -1)) {
			MessageBox::Show("Username '" + txtUsername->Text + "' sudah digunakan petugas lain!",
				"Duplikasi Username", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			mysql_close(conn);
			return;
		}

		std::string query = "INSERT INTO users (username, password, nama_lengkap, role) VALUES ('" +
			uname + "', '" + hashedPass + "', '" + nama + "', '" + role + "')";

		if (mysql_query(conn, query.c_str()) == 0) {
			MessageBox::Show("Akun petugas baru berhasil ditambahkan (password terenkripsi SHA-256).",
				"Sukses", MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetFormPetugas();
			loadDataPetugas();
		}
		else {
			MessageBox::Show("Gagal menambah petugas: " + gcnew String(mysql_error(conn)),
				"Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
		mysql_close(conn);
	}

	private: System::Void btnUpdate_Click(System::Object^ sender, System::EventArgs^ e) {
		if (selectedUserId <= 0) {
			MessageBox::Show("Pilih baris petugas pada tabel terlebih dahulu sebelum Update!",
				"Info", MessageBoxButtons::OK, MessageBoxIcon::Information);
			return;
		}
		if (System::String::IsNullOrWhiteSpace(txtNama->Text) ||
			System::String::IsNullOrWhiteSpace(txtUsername->Text)) {
			MessageBox::Show("Nama Lengkap dan Username tidak boleh kosong!",
				"Validasi", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}

		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string nama = escapeString(conn, msclr::interop::marshal_as<std::string>(txtNama->Text));
		std::string uname = escapeString(conn, msclr::interop::marshal_as<std::string>(txtUsername->Text));
		std::string role = escapeString(conn, msclr::interop::marshal_as<std::string>(cmbRole->Text));

		if (cekUsernameTerpakai(conn, uname, selectedUserId)) {
			MessageBox::Show("Username '" + txtUsername->Text + "' sudah dipakai akun lain!",
				"Duplikasi Username", MessageBoxButtons::OK, MessageBoxIcon::Warning);
			mysql_close(conn);
			return;
		}

		std::string query;
		if (!System::String::IsNullOrWhiteSpace(txtPassword->Text)) {
			std::string rawPass = msclr::interop::marshal_as<std::string>(txtPassword->Text);
			std::string hashedPass = sha256(rawPass);
			query = "UPDATE users SET nama_lengkap='" + nama + "', username='" + uname +
				"', role='" + role + "', password='" + hashedPass +
				"' WHERE id=" + std::to_string(selectedUserId);
		}
		else {
			query = "UPDATE users SET nama_lengkap='" + nama + "', username='" + uname +
				"', role='" + role + "' WHERE id=" + std::to_string(selectedUserId);
		}

		if (mysql_query(conn, query.c_str()) == 0) {
			MessageBox::Show("Data akun petugas ID " + selectedUserId.ToString() + " berhasil diperbarui!",
				"Sukses", MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetFormPetugas();
			loadDataPetugas();
		}
		else {
			MessageBox::Show("Gagal update akun: " + gcnew String(mysql_error(conn)),
				"Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
		mysql_close(conn);
	}

	private: System::Void btnHapus_Click(System::Object^ sender, System::EventArgs^ e) {
		if (selectedUserId <= 0) {
			MessageBox::Show("Pilih baris petugas pada tabel yang ingin dihapus!",
				"Info", MessageBoxButtons::OK, MessageBoxIcon::Information);
			return;
		}

		if (selectedUserId == adminIdAktif) {
			MessageBox::Show("DITOLAK: Anda tidak dapat menghapus akun Super Admin yang sedang aktif digunakan login!",
				"Proteksi Keamanan", MessageBoxButtons::OK, MessageBoxIcon::Stop);
			return;
		}

		if (MessageBox::Show("Yakin menghapus permanen akun petugas '" + txtNama->Text + "'?",
			"Konfirmasi Hapus", MessageBoxButtons::YesNo, MessageBoxIcon::Question) != System::Windows::Forms::DialogResult::Yes) {
			return;
		}

		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string delQuery = "DELETE FROM users WHERE id = " + std::to_string(selectedUserId);
		if (mysql_query(conn, delQuery.c_str()) == 0) {
			mysql_query(conn, "ALTER TABLE users AUTO_INCREMENT = 1");
			MessageBox::Show("Akun petugas berhasil dihapus.", "Sukses",
				MessageBoxButtons::OK, MessageBoxIcon::Information);
			resetFormPetugas();
			loadDataPetugas();
		}
		mysql_close(conn);
	}

	private: System::Void btnReset_Click(System::Object^ sender, System::EventArgs^ e) {
		resetFormPetugas();
	}

	private: System::Void btnExport_Click(System::Object^ sender, System::EventArgs^ e) {
		MYSQL* conn = connectDatabase();
		if (!conn) return;

		std::string query = "SELECT id, nama_lengkap, username, role FROM users ORDER BY id ASC";
		if (mysql_query(conn, query.c_str()) == 0) {
			MYSQL_RES* res = mysql_store_result(conn);
			if (res && mysql_num_rows(res) > 0) {
				time_t now = time(nullptr);
				tm ltm{};
				localtime_s(&ltm, &now);
				std::ostringstream fname;
				fname << "Laporan_Petugas_SIMRS_" << (1900 + ltm.tm_year)
					<< std::setw(2) << std::setfill('0') << (1 + ltm.tm_mon)
					<< std::setw(2) << std::setfill('0') << ltm.tm_mday << "_"
					<< std::setw(2) << std::setfill('0') << ltm.tm_hour
					<< std::setw(2) << std::setfill('0') << ltm.tm_min
					<< std::setw(2) << std::setfill('0') << ltm.tm_sec << ".csv";

				std::ofstream file(fname.str(), std::ios::binary);
				file << "\xEF\xBB\xBF" << "sep=;\n";
				file << "ID Petugas;Nama Lengkap;Username;Role / Jabatan\n";

				MYSQL_ROW row;
				while ((row = mysql_fetch_row(res))) {
					for (int i = 0; i < 4; i++) {
						std::string val = row[i] ? row[i] : "-";
						for (char& c : val) if (c == ';' || c == '\n' || c == '\r') c = ' ';
						file << val << (i < 3 ? ";" : "\n");
					}
				}
				file.close();
				MessageBox::Show("Export daftar petugas berhasil!\nFile: " + gcnew String(fname.str().c_str()),
					"Export Excel", MessageBoxButtons::OK, MessageBoxIcon::Information);
			}
			if (res) mysql_free_result(res);
		}
		mysql_close(conn);
	}

	private: System::Void btnLogout_Click(System::Object^ sender, System::EventArgs^ e) {
		this->Close();
	}

	protected:
		~PetugasForm()
		{
			if (components)
			{
				delete components;
			}
		}

	private: System::Windows::Forms::Panel^ pnlTopBar;
	private: System::Windows::Forms::Label^ lblHeaderTitle;
	private: System::Windows::Forms::Label^ lblAdmin;
	private: System::Windows::Forms::Button^ btnLogout;
	private: System::Windows::Forms::GroupBox^ groupBox1;
	private: System::Windows::Forms::Panel^ pnlTargetBadge;
	private: System::Windows::Forms::Label^ lblIdTarget;
	private: System::Windows::Forms::Label^ lblNama;
	private: System::Windows::Forms::TextBox^ txtNama;
	private: System::Windows::Forms::Label^ lblUsername;
	private: System::Windows::Forms::TextBox^ txtUsername;
	private: System::Windows::Forms::Label^ lblPassword;
	private: System::Windows::Forms::TextBox^ txtPassword;
	private: System::Windows::Forms::CheckBox^ chkShowPass;
	private: System::Windows::Forms::Label^ lblRole;
	private: System::Windows::Forms::ComboBox^ cmbRole;
	private: System::Windows::Forms::Button^ btnTambah;
	private: System::Windows::Forms::Button^ btnUpdate;
	private: System::Windows::Forms::Button^ btnReset;
	private: System::Windows::Forms::Button^ btnHapus;
	private: System::Windows::Forms::GroupBox^ groupBox2;
	private: System::Windows::Forms::DataGridView^ dgvPetugas;
	private: System::Windows::Forms::Label^ lblHintPetugas;
	private: System::Windows::Forms::Button^ btnExport;

	private:
		System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle1 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle2 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::Windows::Forms::DataGridViewCellStyle^ dataGridViewCellStyle3 = (gcnew System::Windows::Forms::DataGridViewCellStyle());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(PetugasForm::typeid));
			this->pnlTopBar = (gcnew System::Windows::Forms::Panel());
			this->btnLogout = (gcnew System::Windows::Forms::Button());
			this->lblAdmin = (gcnew System::Windows::Forms::Label());
			this->lblHeaderTitle = (gcnew System::Windows::Forms::Label());
			this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
			this->btnHapus = (gcnew System::Windows::Forms::Button());
			this->btnReset = (gcnew System::Windows::Forms::Button());
			this->btnUpdate = (gcnew System::Windows::Forms::Button());
			this->btnTambah = (gcnew System::Windows::Forms::Button());
			this->cmbRole = (gcnew System::Windows::Forms::ComboBox());
			this->lblRole = (gcnew System::Windows::Forms::Label());
			this->chkShowPass = (gcnew System::Windows::Forms::CheckBox());
			this->txtPassword = (gcnew System::Windows::Forms::TextBox());
			this->lblPassword = (gcnew System::Windows::Forms::Label());
			this->txtUsername = (gcnew System::Windows::Forms::TextBox());
			this->lblUsername = (gcnew System::Windows::Forms::Label());
			this->txtNama = (gcnew System::Windows::Forms::TextBox());
			this->lblNama = (gcnew System::Windows::Forms::Label());
			this->pnlTargetBadge = (gcnew System::Windows::Forms::Panel());
			this->lblIdTarget = (gcnew System::Windows::Forms::Label());
			this->groupBox2 = (gcnew System::Windows::Forms::GroupBox());
			this->btnExport = (gcnew System::Windows::Forms::Button());
			this->lblHintPetugas = (gcnew System::Windows::Forms::Label());
			this->dgvPetugas = (gcnew System::Windows::Forms::DataGridView());
			this->pnlTopBar->SuspendLayout();
			this->groupBox1->SuspendLayout();
			this->pnlTargetBadge->SuspendLayout();
			this->groupBox2->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPetugas))->BeginInit();
			this->SuspendLayout();
			// 
			// pnlTopBar
			// 
			this->pnlTopBar->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->pnlTopBar->Controls->Add(this->btnLogout);
			this->pnlTopBar->Controls->Add(this->lblAdmin);
			this->pnlTopBar->Controls->Add(this->lblHeaderTitle);
			this->pnlTopBar->Dock = System::Windows::Forms::DockStyle::Top;
			this->pnlTopBar->Location = System::Drawing::Point(0, 0);
			this->pnlTopBar->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlTopBar->Name = L"pnlTopBar";
			this->pnlTopBar->Size = System::Drawing::Size(1413, 71);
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
			this->btnLogout->Location = System::Drawing::Point(1248, 15);
			this->btnLogout->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnLogout->Name = L"btnLogout";
			this->btnLogout->Size = System::Drawing::Size(141, 42);
			this->btnLogout->TabIndex = 2;
			this->btnLogout->Text = L"Logout";
			this->btnLogout->UseVisualStyleBackColor = false;
			this->btnLogout->Click += gcnew System::EventHandler(this, &PetugasForm::btnLogout_Click);
			// 
			// lblAdmin
			// 
			this->lblAdmin->AutoSize = true;
			this->lblAdmin->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->lblAdmin->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(203)), static_cast<System::Int32>(static_cast<System::Byte>(213)),
				static_cast<System::Int32>(static_cast<System::Byte>(225)));
			this->lblAdmin->Location = System::Drawing::Point(840, 25);
			this->lblAdmin->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblAdmin->Name = L"lblAdmin";
			this->lblAdmin->Size = System::Drawing::Size(141, 21);
			this->lblAdmin->TabIndex = 1;
			this->lblAdmin->Text = L"Super Admin Aktif";
			// 
			// lblHeaderTitle
			// 
			this->lblHeaderTitle->AutoSize = true;
			this->lblHeaderTitle->Font = (gcnew System::Drawing::Font(L"Segoe UI", 12.5F, System::Drawing::FontStyle::Bold));
			this->lblHeaderTitle->ForeColor = System::Drawing::Color::White;
			this->lblHeaderTitle->Location = System::Drawing::Point(27, 21);
			this->lblHeaderTitle->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblHeaderTitle->Name = L"lblHeaderTitle";
			this->lblHeaderTitle->Size = System::Drawing::Size(520, 25);
			this->lblHeaderTitle->TabIndex = 0;
			this->lblHeaderTitle->Text = L"SIMRS  |  Manajemen Akun & Hak Akses Petugas";
			// 
			// groupBox1
			// 
			this->groupBox1->BackColor = System::Drawing::Color::White;
			this->groupBox1->Controls->Add(this->btnHapus);
			this->groupBox1->Controls->Add(this->btnReset);
			this->groupBox1->Controls->Add(this->btnUpdate);
			this->groupBox1->Controls->Add(this->btnTambah);
			this->groupBox1->Controls->Add(this->cmbRole);
			this->groupBox1->Controls->Add(this->lblRole);
			this->groupBox1->Controls->Add(this->chkShowPass);
			this->groupBox1->Controls->Add(this->txtPassword);
			this->groupBox1->Controls->Add(this->lblPassword);
			this->groupBox1->Controls->Add(this->txtUsername);
			this->groupBox1->Controls->Add(this->lblUsername);
			this->groupBox1->Controls->Add(this->txtNama);
			this->groupBox1->Controls->Add(this->lblNama);
			this->groupBox1->Controls->Add(this->pnlTargetBadge);
			this->groupBox1->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->groupBox1->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->groupBox1->Location = System::Drawing::Point(24, 89);
			this->groupBox1->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox1->Name = L"groupBox1";
			this->groupBox1->Padding = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox1->Size = System::Drawing::Size(533, 652);
			this->groupBox1->TabIndex = 1;
			this->groupBox1->TabStop = false;
			this->groupBox1->Text = L"  Formulir Akun Petugas  ";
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
			this->btnHapus->Location = System::Drawing::Point(275, 588);
			this->btnHapus->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnHapus->Name = L"btnHapus";
			this->btnHapus->Size = System::Drawing::Size(237, 44);
			this->btnHapus->TabIndex = 8;
			this->btnHapus->Text = L"Hapus Akun";
			this->btnHapus->UseVisualStyleBackColor = false;
			this->btnHapus->Click += gcnew System::EventHandler(this, &PetugasForm::btnHapus_Click);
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
			this->btnReset->Location = System::Drawing::Point(21, 588);
			this->btnReset->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnReset->Name = L"btnReset";
			this->btnReset->Size = System::Drawing::Size(237, 44);
			this->btnReset->TabIndex = 7;
			this->btnReset->Text = L"Reset Form";
			this->btnReset->UseVisualStyleBackColor = false;
			this->btnReset->Click += gcnew System::EventHandler(this, &PetugasForm::btnReset_Click);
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
			this->btnUpdate->Location = System::Drawing::Point(275, 532);
			this->btnUpdate->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnUpdate->Name = L"btnUpdate";
			this->btnUpdate->Size = System::Drawing::Size(237, 47);
			this->btnUpdate->TabIndex = 6;
			this->btnUpdate->Text = L"Update Akun";
			this->btnUpdate->UseVisualStyleBackColor = false;
			this->btnUpdate->Click += gcnew System::EventHandler(this, &PetugasForm::btnUpdate_Click);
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
			this->btnTambah->Location = System::Drawing::Point(21, 532);
			this->btnTambah->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnTambah->Name = L"btnTambah";
			this->btnTambah->Size = System::Drawing::Size(237, 47);
			this->btnTambah->TabIndex = 5;
			this->btnTambah->Text = L"Tambah Petugas";
			this->btnTambah->UseVisualStyleBackColor = false;
			this->btnTambah->Click += gcnew System::EventHandler(this, &PetugasForm::btnTambah_Click);
			// 
			// cmbRole
			// 
			this->cmbRole->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->cmbRole->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->cmbRole->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F));
			this->cmbRole->FormattingEnabled = true;
			this->cmbRole->Items->AddRange(gcnew cli::array< System::Object^  >(5) {
				L"Admin Pendaftaran", L"Perawat", L"Dokter", L"Farmasi",
					L"Super Admin"
			});
			this->cmbRole->Location = System::Drawing::Point(21, 370);
			this->cmbRole->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->cmbRole->Name = L"cmbRole";
			this->cmbRole->Size = System::Drawing::Size(489, 27);
			this->cmbRole->TabIndex = 4;
			// 
			// lblRole
			// 
			this->lblRole->AutoSize = true;
			this->lblRole->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->lblRole->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->lblRole->Location = System::Drawing::Point(21, 347);
			this->lblRole->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblRole->Name = L"lblRole";
			this->lblRole->Size = System::Drawing::Size(141, 20);
			this->lblRole->TabIndex = 4;
			this->lblRole->Text = L"Role / Jabatan Unit";
			// 
			// chkShowPass
			// 
			this->chkShowPass->AutoSize = true;
			this->chkShowPass->Cursor = System::Windows::Forms::Cursors::Hand;
			this->chkShowPass->Font = (gcnew System::Drawing::Font(L"Segoe UI", 8.75F));
			this->chkShowPass->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(100)), static_cast<System::Int32>(static_cast<System::Byte>(116)),
				static_cast<System::Int32>(static_cast<System::Byte>(139)));
			this->chkShowPass->Location = System::Drawing::Point(21, 308);
			this->chkShowPass->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->chkShowPass->Name = L"chkShowPass";
			this->chkShowPass->Size = System::Drawing::Size(175, 22);
			this->chkShowPass->TabIndex = 3;
			this->chkShowPass->Text = L"Tampilkan password";
			this->chkShowPass->UseVisualStyleBackColor = true;
			this->chkShowPass->CheckedChanged += gcnew System::EventHandler(this, &PetugasForm::chkShowPass_CheckedChanged);
			// 
			// txtPassword
			// 
			this->txtPassword->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtPassword->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtPassword->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F));
			this->txtPassword->Location = System::Drawing::Point(21, 267);
			this->txtPassword->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtPassword->Name = L"txtPassword";
			this->txtPassword->PasswordChar = '*';
			this->txtPassword->Size = System::Drawing::Size(490, 29);
			this->txtPassword->TabIndex = 2;
			// 
			// lblPassword
			// 
			this->lblPassword->AutoSize = true;
			this->lblPassword->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->lblPassword->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->lblPassword->Location = System::Drawing::Point(21, 244);
			this->lblPassword->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblPassword->Name = L"lblPassword";
			this->lblPassword->Size = System::Drawing::Size(371, 20);
			this->lblPassword->TabIndex = 3;
			this->lblPassword->Text = L"Password (Kosongkan saat Update jika tidak diubah)";
			// 
			// txtUsername
			// 
			this->txtUsername->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtUsername->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtUsername->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F));
			this->txtUsername->Location = System::Drawing::Point(21, 196);
			this->txtUsername->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtUsername->Name = L"txtUsername";
			this->txtUsername->Size = System::Drawing::Size(490, 29);
			this->txtUsername->TabIndex = 1;
			// 
			// lblUsername
			// 
			this->lblUsername->AutoSize = true;
			this->lblUsername->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->lblUsername->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->lblUsername->Location = System::Drawing::Point(21, 172);
			this->lblUsername->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblUsername->Name = L"lblUsername";
			this->lblUsername->Size = System::Drawing::Size(120, 20);
			this->lblUsername->TabIndex = 2;
			this->lblUsername->Text = L"Username Login";
			// 
			// txtNama
			// 
			this->txtNama->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtNama->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtNama->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F));
			this->txtNama->Location = System::Drawing::Point(21, 124);
			this->txtNama->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtNama->Name = L"txtNama";
			this->txtNama->Size = System::Drawing::Size(490, 29);
			this->txtNama->TabIndex = 0;
			// 
			// lblNama
			// 
			this->lblNama->AutoSize = true;
			this->lblNama->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9, System::Drawing::FontStyle::Bold));
			this->lblNama->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->lblNama->Location = System::Drawing::Point(21, 101);
			this->lblNama->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblNama->Name = L"lblNama";
			this->lblNama->Size = System::Drawing::Size(174, 20);
			this->lblNama->TabIndex = 1;
			this->lblNama->Text = L"Nama Lengkap Petugas";
			// 
			// pnlTargetBadge
			// 
			this->pnlTargetBadge->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(239)), static_cast<System::Int32>(static_cast<System::Byte>(246)),
				static_cast<System::Int32>(static_cast<System::Byte>(255)));
			this->pnlTargetBadge->Controls->Add(this->lblIdTarget);
			this->pnlTargetBadge->Location = System::Drawing::Point(21, 39);
			this->pnlTargetBadge->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlTargetBadge->Name = L"pnlTargetBadge";
			this->pnlTargetBadge->Size = System::Drawing::Size(491, 44);
			this->pnlTargetBadge->TabIndex = 0;
			// 
			// lblIdTarget
			// 
			this->lblIdTarget->AutoSize = true;
			this->lblIdTarget->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9.75F, System::Drawing::FontStyle::Bold));
			this->lblIdTarget->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(29)), static_cast<System::Int32>(static_cast<System::Byte>(78)),
				static_cast<System::Int32>(static_cast<System::Byte>(216)));
			this->lblIdTarget->Location = System::Drawing::Point(16, 11);
			this->lblIdTarget->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblIdTarget->Name = L"lblIdTarget";
			this->lblIdTarget->Size = System::Drawing::Size(289, 20);
			this->lblIdTarget->TabIndex = 0;
			this->lblIdTarget->Text = L"ID Target Petugas: (Akun Baru)";
			// 
			// groupBox2
			// 
			this->groupBox2->BackColor = System::Drawing::Color::White;
			this->groupBox2->Controls->Add(this->btnExport);
			this->groupBox2->Controls->Add(this->lblHintPetugas);
			this->groupBox2->Controls->Add(this->dgvPetugas);
			this->groupBox2->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->groupBox2->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->groupBox2->Location = System::Drawing::Point(576, 89);
			this->groupBox2->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox2->Name = L"groupBox2";
			this->groupBox2->Padding = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->groupBox2->Size = System::Drawing::Size(813, 652);
			this->groupBox2->TabIndex = 2;
			this->groupBox2->TabStop = false;
			this->groupBox2->Text = L"  Daftar Akun Petugas Terdaftar  ";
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
			this->btnExport->Location = System::Drawing::Point(541, 586);
			this->btnExport->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnExport->Name = L"btnExport";
			this->btnExport->Size = System::Drawing::Size(251, 47);
			this->btnExport->TabIndex = 2;
			this->btnExport->Text = L"Export ke Excel (.csv)";
			this->btnExport->UseVisualStyleBackColor = false;
			this->btnExport->Click += gcnew System::EventHandler(this, &PetugasForm::btnExport_Click);
			// 
			// lblHintPetugas
			// 
			this->lblHintPetugas->AutoSize = true;
			this->lblHintPetugas->Font = (gcnew System::Drawing::Font(L"Segoe UI Semilight", 9, System::Drawing::FontStyle::Italic, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblHintPetugas->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(100)), static_cast<System::Int32>(static_cast<System::Byte>(116)),
				static_cast<System::Int32>(static_cast<System::Byte>(139)));
			this->lblHintPetugas->Location = System::Drawing::Point(21, 599);
			this->lblHintPetugas->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblHintPetugas->Name = L"lblHintPetugas";
			this->lblHintPetugas->Size = System::Drawing::Size(441, 20);
			this->lblHintPetugas->TabIndex = 1;
			this->lblHintPetugas->Text = L"Tip: Klik baris petugas untuk mengubah jabatan atau reset password.";
			// 
			// dgvPetugas
			// 
			this->dgvPetugas->AllowUserToAddRows = false;
			this->dgvPetugas->AllowUserToDeleteRows = false;
			this->dgvPetugas->AllowUserToResizeRows = false;
			dataGridViewCellStyle1->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)),
				static_cast<System::Int32>(static_cast<System::Byte>(250)), static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->dgvPetugas->AlternatingRowsDefaultCellStyle = dataGridViewCellStyle1;
			this->dgvPetugas->AutoSizeColumnsMode = System::Windows::Forms::DataGridViewAutoSizeColumnsMode::Fill;
			this->dgvPetugas->BackgroundColor = System::Drawing::Color::White;
			this->dgvPetugas->BorderStyle = System::Windows::Forms::BorderStyle::None;
			this->dgvPetugas->CellBorderStyle = System::Windows::Forms::DataGridViewCellBorderStyle::SingleHorizontal;
			this->dgvPetugas->ColumnHeadersBorderStyle = System::Windows::Forms::DataGridViewHeaderBorderStyle::None;
			dataGridViewCellStyle2->Alignment = System::Windows::Forms::DataGridViewContentAlignment::MiddleLeft;
			dataGridViewCellStyle2->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)), static_cast<System::Int32>(static_cast<System::Byte>(41)),
				static_cast<System::Int32>(static_cast<System::Byte>(59)));
			dataGridViewCellStyle2->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			dataGridViewCellStyle2->ForeColor = System::Drawing::Color::White;
			dataGridViewCellStyle2->SelectionBackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(30)),
				static_cast<System::Int32>(static_cast<System::Byte>(41)), static_cast<System::Int32>(static_cast<System::Byte>(59)));
			dataGridViewCellStyle2->SelectionForeColor = System::Drawing::Color::White;
			dataGridViewCellStyle2->WrapMode = System::Windows::Forms::DataGridViewTriState::True;
			this->dgvPetugas->ColumnHeadersDefaultCellStyle = dataGridViewCellStyle2;
			this->dgvPetugas->ColumnHeadersHeight = 36;
			this->dgvPetugas->ColumnHeadersHeightSizeMode = System::Windows::Forms::DataGridViewColumnHeadersHeightSizeMode::DisableResizing;
			dataGridViewCellStyle3->Alignment = System::Windows::Forms::DataGridViewContentAlignment::MiddleLeft;
			dataGridViewCellStyle3->BackColor = System::Drawing::Color::White;
			dataGridViewCellStyle3->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			dataGridViewCellStyle3->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			dataGridViewCellStyle3->SelectionBackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(219)),
				static_cast<System::Int32>(static_cast<System::Byte>(234)), static_cast<System::Int32>(static_cast<System::Byte>(254)));
			dataGridViewCellStyle3->SelectionForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(29)),
				static_cast<System::Int32>(static_cast<System::Byte>(78)), static_cast<System::Int32>(static_cast<System::Byte>(216)));
			dataGridViewCellStyle3->WrapMode = System::Windows::Forms::DataGridViewTriState::False;
			this->dgvPetugas->DefaultCellStyle = dataGridViewCellStyle3;
			this->dgvPetugas->EnableHeadersVisualStyles = false;
			this->dgvPetugas->GridColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(226)), static_cast<System::Int32>(static_cast<System::Byte>(232)),
				static_cast<System::Int32>(static_cast<System::Byte>(240)));
			this->dgvPetugas->Location = System::Drawing::Point(21, 42);
			this->dgvPetugas->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->dgvPetugas->MultiSelect = false;
			this->dgvPetugas->Name = L"dgvPetugas";
			this->dgvPetugas->ReadOnly = true;
			this->dgvPetugas->RowHeadersVisible = false;
			this->dgvPetugas->RowHeadersWidth = 51;
			this->dgvPetugas->RowTemplate->Height = 32;
			this->dgvPetugas->SelectionMode = System::Windows::Forms::DataGridViewSelectionMode::FullRowSelect;
			this->dgvPetugas->Size = System::Drawing::Size(771, 529);
			this->dgvPetugas->TabIndex = 0;
			this->dgvPetugas->CellClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PetugasForm::dgvPetugas_CellClick);
			// 
			// PetugasForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(241)), static_cast<System::Int32>(static_cast<System::Byte>(245)),
				static_cast<System::Int32>(static_cast<System::Byte>(249)));
			this->ClientSize = System::Drawing::Size(1413, 763);
			this->Controls->Add(this->groupBox2);
			this->Controls->Add(this->groupBox1);
			this->Controls->Add(this->pnlTopBar);
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->Name = L"PetugasForm";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterScreen;
			this->Text = L"SIMRS - Manajemen Akun Petugas";
			this->Load += gcnew System::EventHandler(this, &PetugasForm::PetugasForm_Load);
			this->pnlTopBar->ResumeLayout(false);
			this->pnlTopBar->PerformLayout();
			this->groupBox1->ResumeLayout(false);
			this->groupBox1->PerformLayout();
			this->pnlTargetBadge->ResumeLayout(false);
			this->pnlTargetBadge->PerformLayout();
			this->groupBox2->ResumeLayout(false);
			this->groupBox2->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPetugas))->EndInit();
			this->ResumeLayout(false);

		}
#pragma endregion
	};
}