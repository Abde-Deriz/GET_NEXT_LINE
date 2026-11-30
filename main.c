

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include "get_next_line_bonus.h"

// char	*get_next_line(int fd)
// {
// 	static char	*leftover[MAX_OPEN_FD];
// 	char		*line;

// 	if (fd < 0 || fd >= MAX_OPEN_FD || BUFFER_SIZE <= 0)
// 		return (NULL);
// 	leftover[fd] = extract_line(leftover[fd], fd);
// 	if (!leftover[fd] || !*leftover[fd])
// 		return (free(leftover[fd]), leftover[fd] = NULL, NULL);
// 	line = get_line(&leftover[fd]);
// 	if (!line)
// 		return (free(leftover[fd]), leftover[fd] = NULL, NULL);
// 	return (line);
// }
int mainnn(void)
{
    int fd;
    fd = open("openfile.txt", O_RDONLY);
	if (fd < 0)
		return (1);
	// {
	// 	char *f = get_next_line(fd);
	// 	printf("%s", f);
	// 	free(f);
	// }

	printf("%s", get_next_line(fd));

	// char *line;
	// while ((line = get_next_line(fd)) != NULL)
	// {
	// 	printf("%s", line);
	// 	free(line);
	// }

    close(fd);
    return (0);
}

int main(void) 
{
	int fd1; int fd2; int fd3; char *line;

	fd1 = open("openfile.txt", O_RDONLY | O_CREAT);
	fd2 = dup(fd1);
	fd3 = dup(fd1);
	if (fd1 < 0 || fd2 < 0 || fd3 < 0)
		return (perror("open"), 1);
	while (1)
	{
		line = get_next_line(fd1);
		if (!line)
			break ;
		printf("FD1: %s\n", line);
		free(line);
		line = get_next_line(fd2);
		if (!line)
			break ;
		printf("FD2: %s\n", line);
		free(line);
		line = get_next_line(fd3);
		if (!line)
			break ;
		printf("FD3: %s\n", line);
		free(line);


	}
	close(fd1);
	close(fd2);
	close(fd3);
	return (0);


}




