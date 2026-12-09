#pragma once
#include <msclr/marshal_cppstd.h>
#include "Models.h"
#include "Database.h"
#include "PasienForm.h"
#include "PetugasForm.h"

namespace SistemRumahSakitGUI {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// Summary for LoginForm
	/// </summary>
	public ref class LoginForm : public System::Windows::Forms::Form
	{
	public:
		LoginForm(void)
		{
			InitializeComponent();
			//
			//TODO: Add the constructor code here
			//
		}

	protected:
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~LoginForm()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::TextBox^ txtUsername;
	protected:

	private: System::Windows::Forms::Label^ lblUsername;
	protected:


	private: System::Windows::Forms::Label^ lblJudul;
	private: System::Windows::Forms::Label^ lblPassword;
	private: System::Windows::Forms::TextBox^ txtPassword;
	private: System::Windows::Forms::CheckBox^ chkShowPass;
	private: System::Windows::Forms::Button^ btnLogin;
	private: System::Windows::Forms::Button^ btnKeluar;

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
			this->txtUsername = (gcnew System::Windows::Forms::TextBox());
			this->lblUsername = (gcnew System::Windows::Forms::Label());
			this->lblJudul = (gcnew System::Windows::Forms::Label());
			this->lblPassword = (gcnew System::Windows::Forms::Label());
			this->txtPassword = (gcnew System::Windows::Forms::TextBox());
			this->chkShowPass = (gcnew System::Windows::Forms::CheckBox());
			this->btnLogin = (gcnew System::Windows::Forms::Button());
			this->btnKeluar = (gcnew System::Windows::Forms::Button());
			this->SuspendLayout();
			// 
			// txtUsername
			// 
			this->txtUsername->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtUsername->Location = System::Drawing::Point(90, 141);
			this->txtUsername->Margin = System::Windows::Forms::Padding(4);
			this->txtUsername->Name = L"txtUsername";
			this->txtUsername->Size = System::Drawing::Size(293, 28);
			this->txtUsername->TabIndex = 0;
			// 
			// lblUsername
			// 
			this->lblUsername->AutoSize = true;
			this->lblUsername->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblUsername->Location = System::Drawing::Point(86, 116);
			this->lblUsername->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblUsername->Name = L"lblUsername";
			this->lblUsername->Size = System::Drawing::Size(53, 21);
			this->lblUsername->TabIndex = 1;
			this->lblUsername->Text = L"Name";
			// 
			// lblJudul
			// 
			this->lblJudul->AutoSize = true;
			this->lblJudul->Font = (gcnew System::Drawing::Font(L"Tahoma", 13.8F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblJudul->Location = System::Drawing::Point(85, 42);
			this->lblJudul->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblJudul->Name = L"lblJudul";
			this->lblJudul->Size = System::Drawing::Size(466, 28);
			this->lblJudul->TabIndex = 2;
			this->lblJudul->Text = L"PORTAL SIMRS - RUMAH SAKIT UMUM";
			// 
			// lblPassword
			// 
			this->lblPassword->AutoSize = true;
			this->lblPassword->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->lblPassword->Location = System::Drawing::Point(86, 190);
			this->lblPassword->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblPassword->Name = L"lblPassword";
			this->lblPassword->Size = System::Drawing::Size(81, 21);
			this->lblPassword->TabIndex = 3;
			this->lblPassword->Text = L"Password";
			// 
			// txtPassword
			// 
			this->txtPassword->Font = (gcnew System::Drawing::Font(L"Tahoma", 10.2F, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->txtPassword->Location = System::Drawing::Point(90, 215);
			this->txtPassword->Margin = System::Windows::Forms::Padding(4);
			this->txtPassword->Name = L"txtPassword";
			this->txtPassword->PasswordChar = '*';
			this->txtPassword->Size = System::Drawing::Size(181, 28);
			this->txtPassword->TabIndex = 4;
			// 
			// chkShowPass
			// 
			this->chkShowPass->AutoSize = true;
			this->chkShowPass->Location = System::Drawing::Point(90, 251);
			this->chkShowPass->Margin = System::Windows::Forms::Padding(4);
			this->chkShowPass->Name = L"chkShowPass";
			this->chkShowPass->Size = System::Drawing::Size(125, 20);
			this->chkShowPass->TabIndex = 5;
			this->chkShowPass->Text = L"Show Password";
			this->chkShowPass->UseVisualStyleBackColor = true;
			this->chkShowPass->CheckedChanged += gcnew System::EventHandler(this, &LoginForm::chkShowPass_CheckedChanged);
			// 
			// btnLogin
			// 
			this->btnLogin->BackColor = System::Drawing::Color::DarkGreen;
			this->btnLogin->Font = (gcnew System::Drawing::Font(L"Microsoft Sans Serif", 7.8F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnLogin->ForeColor = System::Drawing::SystemColors::ButtonHighlight;
			this->btnLogin->Location = System::Drawing::Point(89, 334);
			this->btnLogin->Margin = System::Windows::Forms::Padding(4);
			this->btnLogin->Name = L"btnLogin";
			this->btnLogin->Size = System::Drawing::Size(133, 41);
			this->btnLogin->TabIndex = 6;
			this->btnLogin->Text = L"Login";
			this->btnLogin->UseVisualStyleBackColor = false;
			this->btnLogin->Click += gcnew System::EventHandler(this, &LoginForm::btnLogin_Click);
			// 
			// btnKeluar
			// 
			this->btnKeluar->BackColor = System::Drawing::Color::Maroon;
			this->btnKeluar->Font = (gcnew System::Drawing::Font(L"Microsoft Sans Serif", 7.8F, System::Drawing::FontStyle::Bold, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->btnKeluar->ForeColor = System::Drawing::SystemColors::ButtonHighlight;
			this->btnKeluar->Location = System::Drawing::Point(416, 334);
			this->btnKeluar->Margin = System::Windows::Forms::Padding(4);
			this->btnKeluar->Name = L"btnKeluar";
			this->btnKeluar->Size = System::Drawing::Size(133, 41);
			this->btnKeluar->TabIndex = 7;
			this->btnKeluar->Text = L"Keluar";
			this->btnKeluar->UseVisualStyleBackColor = false;
			this->btnKeluar->Click += gcnew System::EventHandler(this, &LoginForm::btnKeluar_Click);
			// 
			// LoginForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(682, 423);
			this->Controls->Add(this->btnKeluar);
			this->Controls->Add(this->btnLogin);
			this->Controls->Add(this->chkShowPass);
			this->Controls->Add(this->txtPassword);
			this->Controls->Add(this->lblPassword);
			this->Controls->Add(this->lblJudul);
			this->Controls->Add(this->lblUsername);
			this->Controls->Add(this->txtUsername);
			this->Margin = System::Windows::Forms::Padding(4);
			this->Name = L"LoginForm";
			this->Text = L"LoginForm";
			this->Load += gcnew System::EventHandler(this, &LoginForm::LoginForm_Load);
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion
	private: System::Void btnLogin_Click(System::Object^ sender, System::EventArgs^ e) {
		// 1. Validasi kolom tidak boleh kosong
		if (System::String::IsNullOrWhiteSpace(txtUsername->Text) ||
			System::String::IsNullOrWhiteSpace(txtPassword->Text)) {
			MessageBox::Show("Username dan Password wajib diisi!", "Peringatan",
				MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}
			// 2. Konversi System::String^ (GUI) ke std::string (C++ Native)
			std::string uname = msclr::interop::marshal_as<std::string>(txtUsername->Text);
			std::string rawPass = msclr::interop::marshal_as<std::string>(txtPassword->Text);

			// 3. Buka koneksi MySQL Laragon
			MYSQL* conn = connectDatabase();
			if (!conn) {
				MessageBox::Show("Gagal terhubung ke database MySQL Laragon (simrs).\nPastikan Laragon sudah dijalankan.",
					"Error Koneksi", MessageBoxButtons::OK, MessageBoxIcon::Error);
				return;
			}

			// 4. Hash SHA-256 & cocokkan ke tabel users
			std::string hashedPass = sha256(rawPass);
			std::string query = "SELECT id, username, nama_lengkap, role FROM users WHERE username = '" +
				escapeString(conn, uname) + "' AND password = '" + hashedPass + "' LIMIT 1";

			if (mysql_query(conn, query.c_str()) != 0) {
				MessageBox::Show("Terjadi kesalahan query database.", "Error",
					MessageBoxButtons::OK, MessageBoxIcon::Error);
				mysql_close(conn);
				return;
			}

			MYSQL_RES* res = mysql_store_result(conn);
			if (res && mysql_num_rows(res) > 0) {
				MYSQL_ROW row = mysql_fetch_row(res);
				int userId = std::stoi(row[0]);
				String^ namaLengkap = gcnew String(row[2]);
				String^ role = gcnew String(row[3]);

				mysql_free_result(res);
				mysql_close(conn);

				MessageBox::Show("Login Berhasil! Selamat bertugas, " + namaLengkap + " (" + role + ").",
					"Akses Diterima", MessageBoxButtons::OK, MessageBoxIcon::Information);

				txtUsername->Clear();
				txtPassword->Clear();

				// 5. Pemisahan 2 Rute Berdasarkan Role
				this->Hide();
				if (role == "Super Admin") {
					// Rute 2: Buka form manajemen akun petugas
					 PetugasForm^ formAdmin = gcnew PetugasForm(userId, namaLengkap);
					 formAdmin->ShowDialog();
				}
				else {
					// Rute 1: Buka form CRUD pasien Umum & BPJS
					 PasienForm^ formPasien = gcnew PasienForm(namaLengkap, role);
					 formPasien->ShowDialog();
				}
				this->Show();
			}
			else {
				if (res) mysql_free_result(res);
				mysql_close(conn);
				MessageBox::Show("Username atau Password salah!", "Login Gagal",
					MessageBoxButtons::OK, MessageBoxIcon::Error);
			}
	}
	private: System::Void btnKeluar_Click(System::Object^ sender, System::EventArgs^ e) {
		Application::Exit();
	}
	private: System::Void chkShowPass_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		txtPassword->PasswordChar = chkShowPass->Checked ? '\0' : '*';
	}
private: System::Void LoginForm_Load(System::Object^ sender, System::EventArgs^ e) {
}
};
}
