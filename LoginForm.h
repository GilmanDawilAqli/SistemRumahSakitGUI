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

	public ref class LoginForm : public System::Windows::Forms::Form
	{
	public:
		LoginForm(void)
		{
			InitializeComponent();
		}

	protected:
		~LoginForm()
		{
			if (components)
			{
				delete components;
			}
		}

	private: System::Windows::Forms::Panel^ pnlTopAccent;
	private: System::Windows::Forms::Panel^ pnlCard;
	private: System::Windows::Forms::Label^ lblSubtitle;
	private: System::Windows::Forms::Label^ lblJudul;
	private: System::Windows::Forms::Panel^ pnlDivider;
	private: System::Windows::Forms::Label^ lblUsername;
	private: System::Windows::Forms::TextBox^ txtUsername;
	private: System::Windows::Forms::Label^ lblPassword;
	private: System::Windows::Forms::TextBox^ txtPassword;
	private: System::Windows::Forms::CheckBox^ chkShowPass;
	private: System::Windows::Forms::Button^ btnLogin;
	private: System::Windows::Forms::Button^ btnKeluar;

	private:
		System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(LoginForm::typeid));
			this->pnlTopAccent = (gcnew System::Windows::Forms::Panel());
			this->pnlCard = (gcnew System::Windows::Forms::Panel());
			this->btnKeluar = (gcnew System::Windows::Forms::Button());
			this->btnLogin = (gcnew System::Windows::Forms::Button());
			this->chkShowPass = (gcnew System::Windows::Forms::CheckBox());
			this->txtPassword = (gcnew System::Windows::Forms::TextBox());
			this->lblPassword = (gcnew System::Windows::Forms::Label());
			this->txtUsername = (gcnew System::Windows::Forms::TextBox());
			this->lblUsername = (gcnew System::Windows::Forms::Label());
			this->pnlDivider = (gcnew System::Windows::Forms::Panel());
			this->lblJudul = (gcnew System::Windows::Forms::Label());
			this->lblSubtitle = (gcnew System::Windows::Forms::Label());
			this->pnlCard->SuspendLayout();
			this->SuspendLayout();
			// 
			// pnlTopAccent
			// 
			this->pnlTopAccent->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(13)), static_cast<System::Int32>(static_cast<System::Byte>(148)),
				static_cast<System::Int32>(static_cast<System::Byte>(136)));
			this->pnlTopAccent->Dock = System::Windows::Forms::DockStyle::Top;
			this->pnlTopAccent->Location = System::Drawing::Point(0, 0);
			this->pnlTopAccent->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlTopAccent->Name = L"pnlTopAccent";
			this->pnlTopAccent->Size = System::Drawing::Size(613, 7);
			this->pnlTopAccent->TabIndex = 0;
			// 
			// pnlCard
			// 
			this->pnlCard->BackColor = System::Drawing::Color::White;
			this->pnlCard->Controls->Add(this->btnKeluar);
			this->pnlCard->Controls->Add(this->btnLogin);
			this->pnlCard->Controls->Add(this->chkShowPass);
			this->pnlCard->Controls->Add(this->txtPassword);
			this->pnlCard->Controls->Add(this->lblPassword);
			this->pnlCard->Controls->Add(this->txtUsername);
			this->pnlCard->Controls->Add(this->lblUsername);
			this->pnlCard->Controls->Add(this->pnlDivider);
			this->pnlCard->Controls->Add(this->lblJudul);
			this->pnlCard->Controls->Add(this->lblSubtitle);
			this->pnlCard->Location = System::Drawing::Point(47, 42);
			this->pnlCard->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlCard->Name = L"pnlCard";
			this->pnlCard->Size = System::Drawing::Size(520, 527);
			this->pnlCard->TabIndex = 1;
			// 
			// btnKeluar
			// 
			this->btnKeluar->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(241)), static_cast<System::Int32>(static_cast<System::Byte>(245)),
				static_cast<System::Int32>(static_cast<System::Byte>(249)));
			this->btnKeluar->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnKeluar->FlatAppearance->BorderSize = 0;
			this->btnKeluar->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnKeluar->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->btnKeluar->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(71)), static_cast<System::Int32>(static_cast<System::Byte>(85)),
				static_cast<System::Int32>(static_cast<System::Byte>(105)));
			this->btnKeluar->Location = System::Drawing::Point(43, 416);
			this->btnKeluar->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnKeluar->Name = L"btnKeluar";
			this->btnKeluar->Size = System::Drawing::Size(435, 44);
			this->btnKeluar->TabIndex = 4;
			this->btnKeluar->Text = L"Keluar Aplikasi";
			this->btnKeluar->UseVisualStyleBackColor = false;
			this->btnKeluar->Click += gcnew System::EventHandler(this, &LoginForm::btnKeluar_Click);
			// 
			// btnLogin
			// 
			this->btnLogin->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(13)), static_cast<System::Int32>(static_cast<System::Byte>(148)),
				static_cast<System::Int32>(static_cast<System::Byte>(136)));
			this->btnLogin->Cursor = System::Windows::Forms::Cursors::Hand;
			this->btnLogin->FlatAppearance->BorderSize = 0;
			this->btnLogin->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
			this->btnLogin->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F, System::Drawing::FontStyle::Bold));
			this->btnLogin->ForeColor = System::Drawing::Color::White;
			this->btnLogin->Location = System::Drawing::Point(43, 350);
			this->btnLogin->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->btnLogin->Name = L"btnLogin";
			this->btnLogin->Size = System::Drawing::Size(435, 52);
			this->btnLogin->TabIndex = 3;
			this->btnLogin->Text = L"Masuk ke Sistem";
			this->btnLogin->UseVisualStyleBackColor = false;
			this->btnLogin->Click += gcnew System::EventHandler(this, &LoginForm::btnLogin_Click);
			// 
			// chkShowPass
			// 
			this->chkShowPass->AutoSize = true;
			this->chkShowPass->Cursor = System::Windows::Forms::Cursors::Hand;
			this->chkShowPass->Font = (gcnew System::Drawing::Font(L"Segoe UI", 9));
			this->chkShowPass->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(100)), static_cast<System::Int32>(static_cast<System::Byte>(116)),
				static_cast<System::Int32>(static_cast<System::Byte>(139)));
			this->chkShowPass->Location = System::Drawing::Point(43, 293);
			this->chkShowPass->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->chkShowPass->Name = L"chkShowPass";
			this->chkShowPass->Size = System::Drawing::Size(175, 22);
			this->chkShowPass->TabIndex = 2;
			this->chkShowPass->Text = L"Tampilkan password";
			this->chkShowPass->UseVisualStyleBackColor = true;
			this->chkShowPass->CheckedChanged += gcnew System::EventHandler(this, &LoginForm::chkShowPass_CheckedChanged);
			// 
			// txtPassword
			// 
			this->txtPassword->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtPassword->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtPassword->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F));
			this->txtPassword->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->txtPassword->Location = System::Drawing::Point(43, 246);
			this->txtPassword->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtPassword->Name = L"txtPassword";
			this->txtPassword->PasswordChar = '*';
			this->txtPassword->Size = System::Drawing::Size(434, 31);
			this->txtPassword->TabIndex = 1;
			// 
			// lblPassword
			// 
			this->lblPassword->AutoSize = true;
			this->lblPassword->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->lblPassword->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(51)), static_cast<System::Int32>(static_cast<System::Byte>(65)),
				static_cast<System::Int32>(static_cast<System::Byte>(85)));
			this->lblPassword->Location = System::Drawing::Point(43, 219);
			this->lblPassword->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblPassword->Name = L"lblPassword";
			this->lblPassword->Size = System::Drawing::Size(79, 21);
			this->lblPassword->TabIndex = 4;
			this->lblPassword->Text = L"Password";
			// 
			// txtUsername
			// 
			this->txtUsername->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(248)), static_cast<System::Int32>(static_cast<System::Byte>(250)),
				static_cast<System::Int32>(static_cast<System::Byte>(252)));
			this->txtUsername->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
			this->txtUsername->Font = (gcnew System::Drawing::Font(L"Segoe UI", 10.5F));
			this->txtUsername->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->txtUsername->Location = System::Drawing::Point(43, 165);
			this->txtUsername->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->txtUsername->Name = L"txtUsername";
			this->txtUsername->Size = System::Drawing::Size(434, 31);
			this->txtUsername->TabIndex = 0;
			// 
			// lblUsername
			// 
			this->lblUsername->AutoSize = true;
			this->lblUsername->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 9.5F, System::Drawing::FontStyle::Bold));
			this->lblUsername->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(51)), static_cast<System::Int32>(static_cast<System::Byte>(65)),
				static_cast<System::Int32>(static_cast<System::Byte>(85)));
			this->lblUsername->Location = System::Drawing::Point(43, 138);
			this->lblUsername->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblUsername->Name = L"lblUsername";
			this->lblUsername->Size = System::Drawing::Size(82, 21);
			this->lblUsername->TabIndex = 3;
			this->lblUsername->Text = L"Username";
			// 
			// pnlDivider
			// 
			this->pnlDivider->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(226)), static_cast<System::Int32>(static_cast<System::Byte>(232)),
				static_cast<System::Int32>(static_cast<System::Byte>(240)));
			this->pnlDivider->Location = System::Drawing::Point(43, 113);
			this->pnlDivider->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->pnlDivider->Name = L"pnlDivider";
			this->pnlDivider->Size = System::Drawing::Size(435, 1);
			this->pnlDivider->TabIndex = 2;
			// 
			// lblJudul
			// 
			this->lblJudul->AutoSize = true;
			this->lblJudul->Font = (gcnew System::Drawing::Font(L"Segoe UI", 16.5F, System::Drawing::FontStyle::Bold));
			this->lblJudul->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(15)), static_cast<System::Int32>(static_cast<System::Byte>(23)),
				static_cast<System::Int32>(static_cast<System::Byte>(42)));
			this->lblJudul->Location = System::Drawing::Point(39, 59);
			this->lblJudul->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblJudul->Name = L"lblJudul";
			this->lblJudul->Size = System::Drawing::Size(307, 34);
			this->lblJudul->TabIndex = 1;
			this->lblJudul->Text = L"Portal Login Petugas";
			// 
			// lblSubtitle
			// 
			this->lblSubtitle->AutoSize = true;
			this->lblSubtitle->Font = (gcnew System::Drawing::Font(L"Segoe UI Semibold", 8.5F, System::Drawing::FontStyle::Bold));
			this->lblSubtitle->ForeColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(13)), static_cast<System::Int32>(static_cast<System::Byte>(148)),
				static_cast<System::Int32>(static_cast<System::Byte>(136)));
			this->lblSubtitle->Location = System::Drawing::Point(43, 34);
			this->lblSubtitle->Margin = System::Windows::Forms::Padding(4, 0, 4, 0);
			this->lblSubtitle->Name = L"lblSubtitle";
			this->lblSubtitle->Size = System::Drawing::Size(338, 20);
			this->lblSubtitle->TabIndex = 0;
			this->lblSubtitle->Text = L"SISTEM INFORMASI MANAJEMEN RUMAH SAKIT";
			// 
			// LoginForm
			// 
			this->AcceptButton = this->btnLogin;
			this->AutoScaleDimensions = System::Drawing::SizeF(8, 16);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(241)), static_cast<System::Int32>(static_cast<System::Byte>(245)),
				static_cast<System::Int32>(static_cast<System::Byte>(249)));
			this->ClientSize = System::Drawing::Size(613, 609);
			this->Controls->Add(this->pnlCard);
			this->Controls->Add(this->pnlTopAccent);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->Margin = System::Windows::Forms::Padding(4, 4, 4, 4);
			this->MaximizeBox = false;
			this->Name = L"LoginForm";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterScreen;
			this->Text = L"SIMRS - Login Petugas";
			this->Load += gcnew System::EventHandler(this, &LoginForm::LoginForm_Load);
			this->pnlCard->ResumeLayout(false);
			this->pnlCard->PerformLayout();
			this->ResumeLayout(false);

		}
#pragma endregion

	private: System::Void btnLogin_Click(System::Object^ sender, System::EventArgs^ e) {
		if (System::String::IsNullOrWhiteSpace(txtUsername->Text) ||
			System::String::IsNullOrWhiteSpace(txtPassword->Text)) {
			MessageBox::Show("Username dan Password wajib diisi!", "Peringatan",
				MessageBoxButtons::OK, MessageBoxIcon::Warning);
			return;
		}

		std::string uname = msclr::interop::marshal_as<std::string>(txtUsername->Text);
		std::string rawPass = msclr::interop::marshal_as<std::string>(txtPassword->Text);

		MYSQL* conn = connectDatabase();
		if (!conn) {
			MessageBox::Show("Gagal terhubung ke database MySQL Laragon (simrs).\nPastikan Laragon sudah dijalankan.",
				"Error Koneksi", MessageBoxButtons::OK, MessageBoxIcon::Error);
			return;
		}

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

			this->Hide();
			if (role == "Super Admin") {
				PetugasForm^ formAdmin = gcnew PetugasForm(userId, namaLengkap);
				formAdmin->ShowDialog();
			}
			else {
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