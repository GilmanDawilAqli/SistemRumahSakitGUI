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
	/// Summary for PetugasForm
	/// </summary>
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
			lblAdmin->Text = "Super Admin: " + namaAdminAktif + " (ID: " + adminIdAktif + ")";
		}

	private:
		// Memuat daftar petugas ke DataGridView (kolom password tidak ditampilkan)
		void loadDataPetugas() {
			dgvPetugas->Columns->Clear();
			dgvPetugas->Rows->Clear();

			array<String^>^ headers = { "ID", "Nama Lengkap", "Username", "Role / Jabatan" };
			for each (String ^ h in headers) {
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
			lblIdTarget->Text = "ID Petugas: (Baru)";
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

		   // Klik baris tabel otomatis mengisi kolom input untuk mempermudah Update / Hapus
	private: System::Void dgvPetugas_CellClick(System::Object^ sender, System::Windows::Forms::DataGridViewCellEventArgs^ e) {
		if (e->RowIndex < 0) return;
		DataGridViewRow^ r = dgvPetugas->Rows[e->RowIndex];
		selectedUserId = System::Convert::ToInt32(r->Cells[0]->Value);
		lblIdTarget->Text = "ID Petugas: " + selectedUserId.ToString();
		txtNama->Text = r->Cells[1]->Value->ToString();
		txtUsername->Text = r->Cells[2]->Value->ToString();
		cmbRole->Text = r->Cells[3]->Value->ToString();
		txtPassword->Clear(); // Dikosongkan; hanya diisi jika ingin reset password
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

		// Jika txtPassword diisi -> ikut reset password; jika kosong -> pertahankan password lama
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

		// Proteksi Self-Deletion: Super Admin tidak boleh menghapus akunnya sendiri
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
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~PetugasForm()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::Label^ lblAdmin;
	private: System::Windows::Forms::Label^ lblIdTarget;
	private: System::Windows::Forms::TextBox^ txtNama;
	private: System::Windows::Forms::TextBox^ txtUsername;
private: System::Windows::Forms::TextBox^ txtPassword;


	private: System::Windows::Forms::CheckBox^ chkShowPass;
	private: System::Windows::Forms::ComboBox^ cmbRole;
	private: System::Windows::Forms::GroupBox^ groupBox1;
	private: System::Windows::Forms::Button^ btnHapus;
	private: System::Windows::Forms::Button^ btnReset;
	private: System::Windows::Forms::Button^ btnTambah;
	private: System::Windows::Forms::Button^ btnUpdate;
	private: System::Windows::Forms::GroupBox^ groupBox2;
	private: System::Windows::Forms::Button^ btnLogout;
	private: System::Windows::Forms::Button^ btnExport;
	private: System::Windows::Forms::DataGridView^ dgvPetugas;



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
			this->lblAdmin = (gcnew System::Windows::Forms::Label());
			this->lblIdTarget = (gcnew System::Windows::Forms::Label());
			this->txtNama = (gcnew System::Windows::Forms::TextBox());
			this->txtUsername = (gcnew System::Windows::Forms::TextBox());
			this->txtPassword = (gcnew System::Windows::Forms::TextBox());
			this->chkShowPass = (gcnew System::Windows::Forms::CheckBox());
			this->cmbRole = (gcnew System::Windows::Forms::ComboBox());
			this->groupBox1 = (gcnew System::Windows::Forms::GroupBox());
			this->btnHapus = (gcnew System::Windows::Forms::Button());
			this->btnReset = (gcnew System::Windows::Forms::Button());
			this->btnTambah = (gcnew System::Windows::Forms::Button());
			this->btnUpdate = (gcnew System::Windows::Forms::Button());
			this->groupBox2 = (gcnew System::Windows::Forms::GroupBox());
			this->btnLogout = (gcnew System::Windows::Forms::Button());
			this->btnExport = (gcnew System::Windows::Forms::Button());
			this->dgvPetugas = (gcnew System::Windows::Forms::DataGridView());
			this->groupBox1->SuspendLayout();
			this->groupBox2->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPetugas))->BeginInit();
			this->SuspendLayout();
			// 
			// lblAdmin
			// 
			this->lblAdmin->AutoSize = true;
			this->lblAdmin->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblAdmin->Location = System::Drawing::Point(6, 56);
			this->lblAdmin->Name = L"lblAdmin";
			this->lblAdmin->Size = System::Drawing::Size(184, 21);
			this->lblAdmin->TabIndex = 0;
			this->lblAdmin->Text = L"Super Admin Aktif: -";
			// 
			// lblIdTarget
			// 
			this->lblIdTarget->AutoSize = true;
			this->lblIdTarget->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblIdTarget->ForeColor = System::Drawing::Color::Blue;
			this->lblIdTarget->Location = System::Drawing::Point(6, 77);
			this->lblIdTarget->Name = L"lblIdTarget";
			this->lblIdTarget->Size = System::Drawing::Size(172, 21);
			this->lblIdTarget->TabIndex = 1;
			this->lblIdTarget->Text = L"ID Petugas: (Baru)";
			// 
			// txtNama
			// 
			this->txtNama->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtNama->Location = System::Drawing::Point(10, 101);
			this->txtNama->Name = L"txtNama";
			this->txtNama->Size = System::Drawing::Size(395, 28);
			this->txtNama->TabIndex = 2;
			// 
			// txtUsername
			// 
			this->txtUsername->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtUsername->Location = System::Drawing::Point(10, 135);
			this->txtUsername->Name = L"txtUsername";
			this->txtUsername->Size = System::Drawing::Size(395, 28);
			this->txtUsername->TabIndex = 3;
			// 
			// txtPassword
			// 
			this->txtPassword->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtPassword->Location = System::Drawing::Point(10, 169);
			this->txtPassword->Name = L"txtPassword";
			this->txtPassword->PasswordChar = '*';
			this->txtPassword->Size = System::Drawing::Size(395, 28);
			this->txtPassword->TabIndex = 4;
			// 
			// chkShowPass
			// 
			this->chkShowPass->AutoSize = true;
			this->chkShowPass->Font = (gcnew System::Drawing::Font(L"Tahoma", 7.8F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->chkShowPass->Location = System::Drawing::Point(10, 204);
			this->chkShowPass->Margin = System::Windows::Forms::Padding(4);
			this->chkShowPass->Name = L"chkShowPass";
			this->chkShowPass->Size = System::Drawing::Size(120, 20);
			this->chkShowPass->TabIndex = 6;
			this->chkShowPass->Text = L"Show Password";
			this->chkShowPass->UseVisualStyleBackColor = true;
			this->chkShowPass->CheckedChanged += gcnew System::EventHandler(this, &PetugasForm::chkShowPass_CheckedChanged);
			// 
			// cmbRole
			// 
			this->cmbRole->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->cmbRole->FormattingEnabled = true;
			this->cmbRole->Items->AddRange(gcnew cli::array< System::Object^  >(20) {
				L"", L"", L"", L"Admin Pendaftaran", L"", L"", L"",
					L"Perawat", L"", L"", L"", L"Dokter", L"", L"", L"", L"Farmasi", L"", L"", L"", L"Super Admin"
			});
			this->cmbRole->Location = System::Drawing::Point(10, 231);
			this->cmbRole->Name = L"cmbRole";
			this->cmbRole->Size = System::Drawing::Size(247, 29);
			this->cmbRole->TabIndex = 7;
			// 
			// groupBox1
			// 
			this->groupBox1->Controls->Add(this->btnHapus);
			this->groupBox1->Controls->Add(this->btnReset);
			this->groupBox1->Controls->Add(this->btnTambah);
			this->groupBox1->Controls->Add(this->btnUpdate);
			this->groupBox1->Controls->Add(this->cmbRole);
			this->groupBox1->Controls->Add(this->chkShowPass);
			this->groupBox1->Controls->Add(this->lblAdmin);
			this->groupBox1->Controls->Add(this->txtPassword);
			this->groupBox1->Controls->Add(this->lblIdTarget);
			this->groupBox1->Controls->Add(this->txtUsername);
			this->groupBox1->Controls->Add(this->txtNama);
			this->groupBox1->Font = (gcnew System::Drawing::Font(L"Tahoma", 12, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->groupBox1->Location = System::Drawing::Point(12, 12);
			this->groupBox1->Name = L"groupBox1";
			this->groupBox1->Size = System::Drawing::Size(450, 489);
			this->groupBox1->TabIndex = 8;
			this->groupBox1->TabStop = false;
			this->groupBox1->Text = L"Input Akun Petugas";
			// 
			// btnHapus
			// 
			this->btnHapus->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnHapus->Location = System::Drawing::Point(301, 445);
			this->btnHapus->Name = L"btnHapus";
			this->btnHapus->Size = System::Drawing::Size(134, 38);
			this->btnHapus->TabIndex = 18;
			this->btnHapus->Text = L"Hapus Akun";
			this->btnHapus->UseVisualStyleBackColor = true;
			this->btnHapus->Click += gcnew System::EventHandler(this, &PetugasForm::btnHapus_Click);
			// 
			// btnReset
			// 
			this->btnReset->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnReset->Location = System::Drawing::Point(10, 445);
			this->btnReset->Name = L"btnReset";
			this->btnReset->Size = System::Drawing::Size(149, 38);
			this->btnReset->TabIndex = 19;
			this->btnReset->Text = L"Reset Form";
			this->btnReset->UseVisualStyleBackColor = true;
			this->btnReset->Click += gcnew System::EventHandler(this, &PetugasForm::btnReset_Click);
			// 
			// btnTambah
			// 
			this->btnTambah->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnTambah->Location = System::Drawing::Point(10, 401);
			this->btnTambah->Name = L"btnTambah";
			this->btnTambah->Size = System::Drawing::Size(149, 38);
			this->btnTambah->TabIndex = 16;
			this->btnTambah->Text = L"Tambah Petugas";
			this->btnTambah->UseVisualStyleBackColor = true;
			this->btnTambah->Click += gcnew System::EventHandler(this, &PetugasForm::btnTambah_Click);
			// 
			// btnUpdate
			// 
			this->btnUpdate->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnUpdate->Location = System::Drawing::Point(301, 401);
			this->btnUpdate->Name = L"btnUpdate";
			this->btnUpdate->Size = System::Drawing::Size(134, 38);
			this->btnUpdate->TabIndex = 17;
			this->btnUpdate->Text = L"Update Akun";
			this->btnUpdate->UseVisualStyleBackColor = true;
			this->btnUpdate->Click += gcnew System::EventHandler(this, &PetugasForm::btnUpdate_Click);
			// 
			// groupBox2
			// 
			this->groupBox2->Controls->Add(this->btnLogout);
			this->groupBox2->Controls->Add(this->btnExport);
			this->groupBox2->Controls->Add(this->dgvPetugas);
			this->groupBox2->Font = (gcnew System::Drawing::Font(L"Tahoma", 12, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->groupBox2->Location = System::Drawing::Point(468, 12);
			this->groupBox2->Name = L"groupBox2";
			this->groupBox2->Size = System::Drawing::Size(502, 489);
			this->groupBox2->TabIndex = 24;
			this->groupBox2->TabStop = false;
			this->groupBox2->Text = L"Tabel Daftar Pasien & Export";
			// 
			// btnLogout
			// 
			this->btnLogout->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnLogout->Location = System::Drawing::Point(354, 445);
			this->btnLogout->Name = L"btnLogout";
			this->btnLogout->Size = System::Drawing::Size(132, 38);
			this->btnLogout->TabIndex = 22;
			this->btnLogout->Text = L"Logout";
			this->btnLogout->UseVisualStyleBackColor = true;
			this->btnLogout->Click += gcnew System::EventHandler(this, &PetugasForm::btnLogout_Click);
			// 
			// btnExport
			// 
			this->btnExport->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnExport->Location = System::Drawing::Point(15, 445);
			this->btnExport->Name = L"btnExport";
			this->btnExport->Size = System::Drawing::Size(203, 38);
			this->btnExport->TabIndex = 21;
			this->btnExport->Text = L"Export ke Excel (.csv)";
			this->btnExport->UseVisualStyleBackColor = true;
			this->btnExport->Click += gcnew System::EventHandler(this, &PetugasForm::btnExport_Click);
			// 
			// dgvPetugas
			// 
			this->dgvPetugas->AllowUserToAddRows = false;
			this->dgvPetugas->AutoSizeColumnsMode = System::Windows::Forms::DataGridViewAutoSizeColumnsMode::AllCells;
			this->dgvPetugas->ColumnHeadersHeightSizeMode = System::Windows::Forms::DataGridViewColumnHeadersHeightSizeMode::AutoSize;
			this->dgvPetugas->Location = System::Drawing::Point(6, 41);
			this->dgvPetugas->Name = L"dgvPetugas";
			this->dgvPetugas->ReadOnly = true;
			this->dgvPetugas->RowHeadersWidth = 51;
			this->dgvPetugas->RowTemplate->Height = 24;
			this->dgvPetugas->SelectionMode = System::Windows::Forms::DataGridViewSelectionMode::FullRowSelect;
			this->dgvPetugas->Size = System::Drawing::Size(490, 398);
			this->dgvPetugas->TabIndex = 12;
			this->dgvPetugas->CellClick += gcnew System::Windows::Forms::DataGridViewCellEventHandler(this, &PetugasForm::dgvPetugas_CellClick);
			// 
			// PetugasForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(982, 513);
			this->Controls->Add(this->groupBox2);
			this->Controls->Add(this->groupBox1);
			this->Name = L"PetugasForm";
			this->Text = L"PetugasForm";
			this->Load += gcnew System::EventHandler(this, &PetugasForm::PetugasForm_Load);
			this->groupBox1->ResumeLayout(false);
			this->groupBox1->PerformLayout();
			this->groupBox2->ResumeLayout(false);
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->dgvPetugas))->EndInit();
			this->ResumeLayout(false);

		}
#pragma endregion
};
}
