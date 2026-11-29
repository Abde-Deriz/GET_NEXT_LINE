/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: askantar <askantar@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 21:47:12 by askantar          #+#    #+#             */
/*   Updated: 2026/11/29 21:58:55 by askantar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

// check norms check old code 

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

	/*
	1. Integer overflow (the immediate problem)
	SIZE_MAX + 1 == 0
	without + 1  
	Because there isn't enough available memory to allocate that much space.
	can only allocate INT_MAX  and failed 21...79
	*/
	buffer = malloc(sizeof(char) * ((size_t)BUFFER_SIZE + 1));
	if (!buffer)
		return (NULL);
	if (!leftover)
	{
		leftover = ft_strdup("");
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
	int		i;

	i = 0;
	while ((*leftover)[i] && (*leftover)[i] != '\n')
		i++;
	if ((*leftover)[i] == '\n')
		i++;
	line = ft_strdup(*leftover);
	if (!line)
		return (NULL);
	line[i] = '\0';
	if ((*leftover)[i] != '\0')
	{
		tmp = ft_strdup((*leftover + i));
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
