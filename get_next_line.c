/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: askantar <askantar@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 11:44:29 by askantar          #+#    #+#             */
/*   Updated: 2026/12/03 09:17:24 by askantar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line.h"

static char	*read_buffer(char *leftover, int fd, char *buffer)
{
	char	*tmp;
	ssize_t	bytes_read;

	while (!leftover || !fn_line(leftover, '\n'))
	{
		bytes_read = read(fd, buffer, (size_t)BUFFER_SIZE);
		if (bytes_read == -1)
			return (free(leftover), NULL);
		if (bytes_read == 0)
			break ;
		buffer[bytes_read] = '\0';
		tmp = ft_strjoin(leftover, buffer);
		if (!tmp)
			return (free(leftover), NULL);
		free(leftover);
		leftover = tmp;
	}
	return (leftover);
}

static char	*extract_line(char *leftover, int fd)
{
	char	*buffer;

	buffer = malloc(sizeof(char) * ((size_t)BUFFER_SIZE + 1));
	if (!buffer)
		return (NULL);
	if (!leftover)
	{
		leftover = ft_strndup("", 1);
		if (!leftover)
			return (free(buffer), NULL);
	}
	leftover = read_buffer(leftover, fd, buffer);
	if (!leftover)
		return (free(buffer), NULL);
	free(buffer);
	if (!leftover || !*leftover)
		return (free(leftover), leftover = NULL, NULL);
	return (leftover);
}

static char	*get_line(char **leftover)
{
	char	*tmp;
	char	*line;
	size_t		i;

	i = 0;
	while ((*leftover)[i] && (*leftover)[i] != '\n')
		i++;
	if ((*leftover)[i] == '\n')
		i++;
	line = ft_strndup(*leftover, i);
	if (!line)
		return (NULL);
	line[i] = '\0';
	if ((*leftover)[i] != '\0')
	{
		tmp = ft_strndup((*leftover + i), ft_strlen(*leftover + i));
		if (!tmp)
			return (free(line), free(*leftover), *leftover = NULL, NULL);
	}
	else
		tmp = NULL;
	free(*leftover);
	*leftover = tmp;
	return (line);
}

char	*get_next_line(int fd)
{
	static char	*leftover;
	char		*line;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	leftover = extract_line(leftover, fd);
	if (!leftover || !*leftover)
		return (free(leftover), leftover = NULL, NULL);
	line = get_line(&leftover);
	if (!line)
		return (free(leftover), leftover = NULL, NULL);
	return (line);
}
