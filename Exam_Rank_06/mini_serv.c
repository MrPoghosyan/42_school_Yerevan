#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <netinet/ip.h>
#include <sys/select.h>

int		count = 0, max_fd = 0, sockfd = 0;
int		ids[65536];
char	*msgs[65536];

char	*out_buf[65536];
size_t	out_len[65536], out_off[65536], out_cap[65536];

fd_set	rfds, wfds, afds;
char	buf_read[1001], buf_write[1000];

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

void	fatal_error(void)
{
	write(2, "Fatal error\n", 12);
	exit(1);
}

/* Append str to the client's outgoing buffer (amortized O(len(str))). */
void	queue_message(int fd, char *str)
{
	size_t	n, i, newcap;
	char	*tmp;

	n = strlen(str);
	if (out_off[fd] > 0 && out_off[fd] * 2 >= out_len[fd])
	{
		i = 0;
		while (out_off[fd] + i < out_len[fd])
		{
			out_buf[fd][i] = out_buf[fd][out_off[fd] + i];
			i++;
		}
		out_len[fd] -= out_off[fd];
		out_off[fd] = 0;
	}
	if (out_len[fd] + n > out_cap[fd])
	{
		newcap = out_cap[fd] ? out_cap[fd] : 256;
		while (newcap < out_len[fd] + n)
			newcap *= 2;
		tmp = realloc(out_buf[fd], newcap);
		if (tmp == NULL)
			fatal_error();
		out_buf[fd] = tmp;
		out_cap[fd] = newcap;
	}
	i = 0;
	while (i < n)
	{
		out_buf[fd][out_len[fd] + i] = str[i];
		i++;
	}
	out_len[fd] += n;
}

void	notify_other(int author, char *str)
{
	for (int fd = 0; fd <= max_fd; fd++)
	{
		if (fd != sockfd && fd != author && FD_ISSET(fd, &afds))
			queue_message(fd, str);
	}
}

void	register_client(int fd)
{
	if (fd > max_fd)
		max_fd = fd;
	ids[fd] = count++;
	msgs[fd] = NULL;
	out_buf[fd] = NULL;
	out_len[fd] = 0;
	out_off[fd] = 0;
	out_cap[fd] = 0;
	FD_SET(fd, &afds);
	sprintf(buf_write, "server: client %d just arrived\n", ids[fd]);
	notify_other(fd, buf_write);
}

void	remove_client(int fd)
{
	sprintf(buf_write, "server: client %d just left\n", ids[fd]);
	notify_other(fd, buf_write);
	free(msgs[fd]);
	free(out_buf[fd]);
	msgs[fd] = NULL;
	out_buf[fd] = NULL;
	out_len[fd] = 0;
	out_off[fd] = 0;
	out_cap[fd] = 0;
	FD_CLR(fd, &afds);
	close(fd);
	if (fd == max_fd)
	{
		while (max_fd > sockfd && !FD_ISSET(max_fd, &afds))
			max_fd--;
	}
}

void	send_msg(int fd)
{
	char	*msg;
	int		ret;

	while ((ret = extract_message(&msgs[fd], &msg)) == 1)
	{
		sprintf(buf_write, "client %d: ", ids[fd]);
		notify_other(fd, buf_write);
		notify_other(fd, msg);
		free(msg);
	}
	if (ret == -1)
		fatal_error();
}

/* Send as much pending data as the socket accepts right now. */
void	flush_messages(int fd)
{
	ssize_t	sent;
	size_t	len;

	if (out_len[fd] == out_off[fd])
		return ;
	len = out_len[fd] - out_off[fd];
	if (len > 1000)
		len = 1000;
	sent = send(fd, out_buf[fd] + out_off[fd], len, MSG_NOSIGNAL);
	if (sent <= 0)
	{
		remove_client(fd);
		return ;
	}
	out_off[fd] += sent;
	if (out_off[fd] == out_len[fd])
	{
		out_off[fd] = 0;
		out_len[fd] = 0;
	}
}

int		main(int ac, char **av)
{
	struct sockaddr_in	servaddr;
	socklen_t			addr_len;
	int					client_fd, read_bytes;

	if (ac != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}

	FD_ZERO(&afds);
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0)
		fatal_error();
	max_fd = sockfd;
	FD_SET(sockfd, &afds);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433);
	servaddr.sin_port = htons(atoi(av[1]));

	if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)))
		fatal_error();
	if (listen(sockfd, SOMAXCONN))
		fatal_error();

	while (1)
	{
		rfds = afds;
		FD_ZERO(&wfds);
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (fd != sockfd && FD_ISSET(fd, &afds) && out_len[fd] > out_off[fd])
				FD_SET(fd, &wfds);
		}

		if (select(max_fd + 1, &rfds, &wfds, NULL, NULL) < 0)
			fatal_error();

		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (FD_ISSET(fd, &rfds))
			{
				if (fd == sockfd)
				{
					addr_len = sizeof(servaddr);
					client_fd = accept(sockfd, (struct sockaddr *)&servaddr, &addr_len);
					if (client_fd >= FD_SETSIZE)
						close(client_fd);
					else if (client_fd >= 0)
						register_client(client_fd);
				}
				else
				{
					read_bytes = recv(fd, buf_read, 1000, 0);
					if (read_bytes <= 0)
						remove_client(fd);
					else
					{
						buf_read[read_bytes] = '\0';
						msgs[fd] = str_join(msgs[fd], buf_read);
						if (msgs[fd] == NULL)
							fatal_error();
						send_msg(fd);
					}
				}
			}
			if (fd != sockfd && FD_ISSET(fd, &afds) && FD_ISSET(fd, &wfds))
				flush_messages(fd);
		}
	}
	return 0;
}
