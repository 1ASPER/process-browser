FROM gcc:latest

# Устанавливаем ncurses и утилиты
RUN apt-get update && apt-get install -y libncurses-dev nano vim

# Рабочая папка
WORKDIR /app

# Просто запускаем bash, чтобы контейнер не закрылся
CMD ["/bin/bash"]