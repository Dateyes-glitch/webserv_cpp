NAME = webserv
CXX = c++
CXXFLAGS = -Wall -Wextra -std=c++98
SRCS = src/main.cpp \
       src/Server.cpp \
       src/Config.cpp \
       src/Request.cpp \
       src/Response.cpp \
       src/Client.cpp \
       src/CGI.cpp \
       src/Utils.cpp

OBJS = $(SRCS:.cpp=.o)
INCLUDES = -I include

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(OBJS) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re 
