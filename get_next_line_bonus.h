/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.h                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: askantar <askantar@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 21:48:39 by askantar          #+#    #+#             */
/*   Updated: 2026/12/02 21:31:22 by askantar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef GET_NEXT_LINE_BONUS_H
# define GET_NEXT_LINE_BONUS_H

# include <stdlib.h>
# include <unistd.h>

# if BUFFER_SIZE < 0
#  undef BUFFER_SIZE
#  define BUFFER_SIZE 0
# endif

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 42
# endif

# if MAX_OPEN_FD < 0
#  undef MAX_OPEN_FD
#  define MAX_OPEN_FD 0
# endif

# ifndef MAX_OPEN_FD
#  define MAX_OPEN_FD 1048576
# endif

size_t	ft_strlen(const char *s);
char	*ft_strjoin(const char *s1, const char *s2);
char	*ft_strndup(const char *s, size_t n);
int		fn_line(char const *str, int c);
char	*get_next_line(int fd);

#endif