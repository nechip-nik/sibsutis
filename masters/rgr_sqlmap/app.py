from flask import Flask, request, render_template_string
import psycopg2
import hashlib

app = Flask(__name__)


def get_db_connection():
    conn = psycopg2.connect(
        host="localhost",
        database="bankdb",
        user="postgres",
        password="postgres",  # измените если пароль другой
        port=5432
    )
    return conn

# HTML шаблон
HTML_TEMPLATE = """
<!DOCTYPE html>
<html>
<head>
    <title>Банк - Поиск клиента</title>
    <style>
        body { font-family: Arial; margin: 40px; }
        input, button { padding: 8px; margin: 5px; }
        .result { margin-top: 20px; border: 1px solid #ccc; padding: 10px; }
        table { border-collapse: collapse; }
        td, th { border: 1px solid #ddd; padding: 8px; }
    </style>
</head>
<body>
    <h1>Поиск информации о клиенте</h1>
    <form method="POST">
        <label>Email:</label>
        <input type="text" name="email" placeholder="example@mail.ru" required>
        <br>
        <label>Дата рождения:</label>
        <input type="text" name="birth_date" placeholder="YYYY-MM-DD" required>
        <br>
        <button type="submit">Найти</button>
    </form>

    {% if error %}
        <div class="result" style="color: red;">{{ error }}</div>
    {% endif %}

    {% if user %}
        <div class="result">
            <h3>Результат поиска:</h3>
            <table>
                <tr><th>Логин</th><td>{{ user.login }}</td></tr>
                <tr><th>Хэш пароля</th><td>{{ user.password_hash }}</td></tr>
                <tr><th>Email</th><td>{{ user.email }}</td></tr>
                <tr><th>ФИО</th><td>{{ user.full_name }}</td></tr>
                <tr><th>Дата рождения</th><td>{{ user.birth_date }}</td></tr>
                <tr><th>Пол</th><td>{{ user.gender }}</td></tr>
                <tr><th>Баланс</th><td>{{ user.balance }}</td></tr>
            </table>
        </div>
    {% endif %}
</body>
</html>
"""

@app.route('/', methods=['GET', 'POST'])
def index():
    if request.method == 'POST':
        email = request.form.get('email', '')
        birth_date = request.form.get('birth_date', '')
        
        query = f"SELECT login, password_hash, email, full_name, birth_date, gender, balance FROM clients WHERE email = '{email}' AND birth_date = '{birth_date}'"
        
        print(f"[SQL] {query}")  # Логирование запроса для отладки
        
        try:
            conn = get_db_connection()
            cur = conn.cursor()
            cur.execute(query)
            result = cur.fetchone()
            cur.close()
            conn.close()
            
            if result:
                user = {
                    'login': result[0],
                    'password_hash': result[1],
                    'email': result[2],
                    'full_name': result[3],
                    'birth_date': result[4],
                    'gender': result[5],
                    'balance': str(result[6])
                }
                return render_template_string(HTML_TEMPLATE, user=user)
            else:
                return render_template_string(HTML_TEMPLATE, error="Клиент не найден")
        except Exception as e:
            return render_template_string(HTML_TEMPLATE, error=f"Ошибка: {e}")
    
    return render_template_string(HTML_TEMPLATE)

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=True)
