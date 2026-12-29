# Три зимние ночи

## Termux (один раз)
    pkg install git gh unzip
    termux-setup-storage
    gh auth login

## Загрузка на GitHub
    cd ~ && unzip ~/storage/downloads/taiga.zip && cd taiga
    git config --global user.name "ВашеИмя"
    git config --global user.email "you@example.com"
    git init -b main && git add . && git commit -m "v0.1"
    gh repo create taiga --private --source=. --push

## Получить APK
    gh run watch
    gh run download -n taiga-apk -D ~/storage/downloads

Ключ подписи новый при каждой сборке: перед установкой новой версии удалите старую.
